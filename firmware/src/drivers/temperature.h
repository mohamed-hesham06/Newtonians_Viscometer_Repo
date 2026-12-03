#pragma once
// DS18B20 probe (asynchronous conversion)
// OWNER: (write your name here)

namespace Temperature {
  void  begin();
  void  update();
  void  request();     // start a conversion, returns immediately
  bool  ready();       // true once the requested value has arrived
  bool  healthy();     // false if the probe is missing or reading is invalid
  float readC();       // last valid value [deg C]
}
