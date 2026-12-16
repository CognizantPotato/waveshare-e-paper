#include "src/Examples/EPD_Test.h"

void setup()
{
    Serial.begin(9600);
    Serial.println(EPD_7in3e_test() == 0 ? "Panel diagnostic complete" : "Panel diagnostic failed");
}

void loop() {}
