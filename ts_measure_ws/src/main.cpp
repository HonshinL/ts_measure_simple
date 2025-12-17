#include "ts_measure.h"
#include <iostream>

int main(int argc, char** argv)
{
    TsMeasure tsMeasure;
    
    if (!tsMeasure.initialize()) {
        return 1;
    }
    
    return tsMeasure.run();
}

