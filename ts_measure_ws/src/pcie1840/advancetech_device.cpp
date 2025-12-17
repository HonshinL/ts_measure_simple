#include <iostream>
#include "pcie1840/advancetech_device.h"


uint32_t getMarkFromValueRange(int valuerange) {
    switch(valuerange) {
        case V_Neg5To5: //2    对应范围[-5V, 5V],其他类似
            return 5000;
            break;
        case V_Neg2To2: //36
            return 2000;
            break;
        case V_Neg1To1: // 5 
            return 1000;
            break;
        case mV_Neg500To500:  //13    对应范围[-500mV, 500mV]
            return 500;
            break;
        case mV_Neg200To200: //15
            return 200;
            break;
        case mV_Neg100To100: //17
            return 100;
            break;
        case V_Neg10To10: //1
            return 10000;
            break;
        default:
            std::cout << "invalid channel" << std::endl;
            exit(0);
            break;
    }
}

float getScalar(int valuerange) {
    // int valuerange = CConfigManager::getInstance().acquire_config.channels_value_range[chan];
    float val = 0.0;
    switch (valuerange) {
        case V_Neg5To5: //2    对应范围[-5V, 5V],其他类似
            val = 10.0/65536.0;
            break;
        case V_Neg2To2: //36
            val = 4.0/65536.0;
            break;
        case V_Neg1To1: // 5
            val = 2.0/65536.0;
            break;
        case mV_Neg500To500:  //13    对应范围[-500mV, 500mV]
            val = 1000.0/65536.0;
            break;
        case mV_Neg200To200: //15
            val = 400.0/65536.0;
            break;
        case mV_Neg100To100: //17
            val = 200.0/65536.0;
            break;
        case V_Neg10To10: //1
            val = 20.0/65536.0;
            break;
        default:
            std::cout << "invalid channel" << std::endl;
            exit(0);
            break;
    
    }
    return val;
}

