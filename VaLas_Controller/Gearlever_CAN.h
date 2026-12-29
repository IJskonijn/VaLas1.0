#include "VaLas_Controller.h"
#include "Gearlever.h"

#ifndef GEARLEVER_CAN_H
#define GEARLEVER_CAN_H

class Gearlever_CAN : public Gearlever {
    
	public:
		Gearlever_CAN(bool* usePedalShiftersPtr);
        virtual void ReadGearLever(void * parameter);
		virtual void Reset();
		virtual void CompleteShiftRequest();
		
	private:
		esp_err_t startCan();
		void readCanBus();
		void recoverCanBus();
		bool isShiftButton(int value);
};
#endif
