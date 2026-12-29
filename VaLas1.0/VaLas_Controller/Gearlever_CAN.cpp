
// GEARLEVER SETTINGS
// FRAME EWM_230h (0x00000230)
// 	SIGNAL W_S, OFFSET: 0, LEN: 1, DESC: Driving program, DATA TYPE BOOL
// 	SIGNAL FPT, OFFSET: 1, LEN: 1, DESC: Driving program button actuated, DATA TYPE BOOL
// 	SIGNAL KD, OFFSET: 2, LEN: 1, DESC: Kickdown, DATA TYPE BOOL
// 	SIGNAL SPERR, OFFSET: 3, LEN: 1, DESC: barrier magnet energized, DATA TYPE BOOL
// 	SIGNAL WHC, OFFSET: 4, LEN: 4, DESC: gear selector lever position (NAG only), DATA TYPE ENUM
// 		ENUM D, RAW: 5, DESC: selector lever in position "D"
// 		ENUM N, RAW: 6, DESC: selector lever in position "N"
// 		ENUM R, RAW: 7, DESC: selector lever in position "R"
// 		ENUM P, RAW: 8, DESC: selector lever in position "P"
// 		ENUM PLUS, RAW: 9, DESC: selector lever in position "+"
// 		ENUM MINUS, RAW: 10, DESC: selector lever in position "-"
// 		ENUM N_ZW_D, RAW: 11, DESC: selector lever in intermediate position "N-D"
// 		ENUM R_ZW_N, RAW: 12, DESC: selector lever in intermediate position "R-N"
// 		ENUM P_ZW_R, RAW: 13, DESC: selector lever in intermediate position "P-R"
// 		ENUM SNV, RAW: 15, DESC: selector lever position unplausible

// Found with Arduino:
// Standard ID: 0x230       DLC: 1  Data: 0x08  ==	8
// Standard ID: 0x230       DLC: 1  Data: 0x18  ==	24
// Standard ID: 0x230       DLC: 1  Data: 0x1D  ==	29
// Standard ID: 0x230       DLC: 1  Data: 0x17  ==	23
// Standard ID: 0x230       DLC: 1  Data: 0x07  ==	7
// Standard ID: 0x230       DLC: 1  Data: 0x0D  ==	13
// Standard ID: 0x230       DLC: 1  Data: 0x0C  ==	12
// Standard ID: 0x230       DLC: 1  Data: 0x06  ==	6
// Standard ID: 0x230       DLC: 1  Data: 0x0B  ==	11
// Standard ID: 0x230       DLC: 1  Data: 0x09  ==	9
// Standard ID: 0x230       DLC: 1  Data: 0x05  ==	5
// Standard ID: 0x230       DLC: 1  Data: 0x0A  ==	10


/*
// Readout with 5v + esp 3.3v
0x18	24 = P?
0x1D	29 = tussen R en P
0x07	7
0x0C	12
0x06	6
0x0B	11
0x09	9
0x05	5
0x0A	10
0x08	8

// Kijken naar winter mode, miss meer in array?
Winter mode (decimaal)
Printing gear on screen: 2
ATF: 0
Buff length: 1
Shifterpositie: 152
Shifterpositie: 157
Shifterpositie: 151
Shifterpositie: 135
Shifterpositie: 140
Shifterpositie: 134
Shifterpositie: 139
Shifterpositie: 137
Shifterpositie: 133
Shifterpositie: 138
Shifterpositie: 24
*/

#include <Arduino.h>
#include <driver/can.h>
#include <soc/can_struct.h>
#include "Gearlever_CAN.h"
#include "TaskStructs.h"
#include "Gearlever_Modded.h"

int canValue = -1;
int oldShiftRequestCanValue = -1;

VaLas_Controller::ShiftRequest* currentShiftRequestCanValue;
Gearlever_Modded* pedalShiftGearLeverInterface;
bool usePedalShifters = false;

const uint32_t leverCanId = 0x230;
const uint32_t rxQueueLength = 32;
const unsigned long staleQueueMs = 500;

bool canInstalled = false;
unsigned long lastCanReadMs = 0;

Gearlever_CAN::Gearlever_CAN(bool* usePedalShiftersPtr)
{
  Serial.println("Using CAN gearlever");
  usePedalShifters = *usePedalShiftersPtr;

  if (usePedalShifters)
  {
    Serial.println("Using extra Modded gearlever logic for pedal shifters");
    pedalShiftGearLeverInterface = new Gearlever_Modded();
  }

  // In normal mode the ESP32 sends acks to received data, in listen-only mode it never drives the bus.
  const can_mode_t canMode = canListenOnly ? CAN_MODE_LISTEN_ONLY : CAN_MODE_NORMAL;
  can_general_config_t generalConfig = CAN_GENERAL_CONFIG_DEFAULT((gpio_num_t)canTxPin, (gpio_num_t)canRxPin, canMode);
  generalConfig.tx_queue_len = 0; // This controller never sends frames
  generalConfig.rx_queue_len = rxQueueLength;

  can_timing_config_t timingConfig = CAN_TIMING_CONFIG_500KBITS();

  // Only queue frames with the shifter ID. In single filter mode a standard ID sits in bits 31-21;
  // mask bits set to 1 are ignored. Other frames are still acknowledged.
  can_filter_config_t filterConfig;
  filterConfig.acceptance_code = leverCanId << 21;
  filterConfig.acceptance_mask = ~((uint32_t)CAN_STD_ID_MASK << 21);
  filterConfig.single_filter = true;

  esp_err_t result = can_driver_install(&generalConfig, &timingConfig, &filterConfig);
  if (result == ESP_OK)
  {
    canInstalled = true;
    // Keeps the bus input recessive when no module is connected
    gpio_pullup_en((gpio_num_t)canRxPin);
    result = startCan();
  }

  if (result == ESP_OK)
    Serial.println(canListenOnly ? "CAN controller Initialized Successfully (listen-only)!" : "CAN controller Initialized Successfully!");
  else
    Serial.println("Error Initializing CAN controller: " + String(esp_err_to_name(result)));
}

// Only call this while the driver is stopped.
esp_err_t Gearlever_CAN::startCan()
{
  // The ESP32 can still send dominant error flags in listen-only mode (chip erratum), and this core has no
  // fix for it. An error counter of 128 makes the controller error passive, so it never drives the bus.
  // The counter is frozen in listen-only mode. Later ESP-IDF versions do the same.
  if (canListenOnly)
    CAN.rx_error_counter_reg.byte = 128;

  return can_start();
}

void Gearlever_CAN::ReadGearLever(void * parameter)
{
  TaskStructs::GearLeverParameters *parameters = (TaskStructs::GearLeverParameters*) parameter;   
  VaLas_Controller::GearLeverPosition* currentLeverPosition = parameters->currentLeverPositionPtr;
  VaLas_Controller::GearLeverPosition* oldLeverPosition = parameters->oldLeverPositionPtr;
  currentShiftRequestCanValue = parameters->currentShiftRequestPtr;

  *oldLeverPosition = *currentLeverPosition;
  oldShiftRequestCanValue = canValue;

  readCanBus();
  
  switch (canValue)
  {
	case 5:
	case 133:
		*currentLeverPosition = VaLas_Controller::GearLeverPosition::Drive;
    if (usePedalShifters)
    {
			Serial.println("usePedalShifters true, reading pedals");
      *currentShiftRequestCanValue = pedalShiftGearLeverInterface->GetShiftRequest(currentLeverPosition, currentShiftRequestCanValue);
    }
		break;
	case 6:
	case 134:
		*currentLeverPosition = VaLas_Controller::GearLeverPosition::Neutral;
		break;
	case 7:
	case 135:
		*currentLeverPosition = VaLas_Controller::GearLeverPosition::Reverse;
    if (usePedalShifters)
    {
			Serial.println("usePedalShifters true, reading pedals");
      *currentShiftRequestCanValue = pedalShiftGearLeverInterface->GetShiftRequest(currentLeverPosition, currentShiftRequestCanValue);
    }
		break;
	case 8:
	case 24:
	case 152:
		*currentLeverPosition = VaLas_Controller::GearLeverPosition::Park;
		break;
	case 9:
	case 137:
		// Only trigger upshift on transition (button press, not hold)
		if (oldShiftRequestCanValue != canValue)
		{
			*currentShiftRequestCanValue = VaLas_Controller::ShiftRequest::UpShift;
			Serial.println("Upshift pressed");
		}
		break;
	case 10:
	case 138:
		// Only trigger downshift on transition (button press, not hold)
		if (oldShiftRequestCanValue != canValue)
		{
			*currentShiftRequestCanValue = VaLas_Controller::ShiftRequest::DownShift;
			Serial.println("Downshift pressed");
		}
		break;
	
	default: // I guess something went wrong...
		break;
  }
}

void Gearlever_CAN::Reset()
{
  // Not much to do here
  // Maybe clear canValue
  canValue = -1;
  oldShiftRequestCanValue = -1;
}

void Gearlever_CAN::CompleteShiftRequest()
{
  *currentShiftRequestCanValue = VaLas_Controller::ShiftRequest::NoShift;
}

void Gearlever_CAN::readCanBus()
{
  if (!canInstalled)
    return;

  recoverCanBus();

  // Nobody read the queue for a while (gear lever override), so drop the old lever and +/- frames
  unsigned long now = millis();
  if (now - lastCanReadMs > staleQueueMs)
    can_clear_receive_queue();
  lastCanReadMs = now;

  // Several frames can arrive between two calls. Use the newest one, but stop where a +/- press
  // starts or ends, so a short press isn't skipped. The remaining frames are read in the next call.
  const int previousValue = canValue;
  bool received = false;
  can_message_t message;

  while (can_receive(&message, 0) == ESP_OK)
  {
    if (message.identifier != leverCanId || message.data_length_code < 1 ||
        (message.flags & (CAN_MSG_FLAG_EXTD | CAN_MSG_FLAG_RTR)))
      continue;

    canValue = message.data[0]; // Offset 4 bevat shifterpositie
    received = true;

    if (canValue != previousValue && (isShiftButton(canValue) || isShiftButton(previousValue)))
      break;
  }

  if (received)
    Serial.println("Shifterpositie: " + String(canValue));
}

bool Gearlever_CAN::isShiftButton(int value)
{
  return value == 9 || value == 137 || value == 10 || value == 138;
}

// The MCP2515 recovered from bus-off by itself, the ESP32 driver has to be told to.
void Gearlever_CAN::recoverCanBus()
{
  can_status_info_t status;
  if (can_get_status_info(&status) != ESP_OK)
    return;

  if (status.state == CAN_STATE_BUS_OFF)
  {
    Serial.println("CAN bus-off, starting recovery");
    can_initiate_recovery();
  }
  else if (status.state == CAN_STATE_STOPPED)
  {
    // Recovery ends in the stopped state
    if (startCan() == ESP_OK)
      Serial.println("CAN controller restarted");
  }
}
