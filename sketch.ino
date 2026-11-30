{
  "version": 1,
  "author": "404ryannotfound",
  "editor": "wokwi",
  "parts": [
    {
      "type": "board-esp32-c6-devkitc-1",
      "id": "esp",
      "top": -76.22,
      "left": 352.79,
      "rotate": 270,
      "attrs": {}
    },
    {
      "type": "wokwi-led-strip",
      "id": "strip1",
      "top": -343.5,
      "left": 278.4,
      "attrs": { "pixels": "32" }
    },
    { "type": "wokwi-microsd-card", "id": "sd1", "top": 19.43, "left": 816.07, "attrs": {} },
    { "type": "wokwi-slide-switch", "id": "sw1", "top": -216.4, "left": 953.5, "attrs": {} },
    { "type": "wokwi-neopixel", "id": "rgb2", "top": -339.5, "left": 1035.8, "attrs": {} },
    {
      "type": "wokwi-pushbutton-6mm",
      "id": "btn1",
      "top": -277.4,
      "left": 368.8,
      "rotate": 90,
      "attrs": { "color": "green", "xray": "1", "label": "Fire" }
    },
    {
      "type": "wokwi-pushbutton-6mm",
      "id": "btn2",
      "top": -277.4,
      "left": 426.4,
      "rotate": 90,
      "attrs": { "color": "green", "xray": "1", "label": "Reload" }
    },
    {
      "type": "wokwi-pushbutton-6mm",
      "id": "btn3",
      "top": -277.4,
      "left": 474.4,
      "rotate": 90,
      "attrs": { "color": "green", "xray": "1", "label": "Select" }
    },
    {
      "type": "wokwi-pushbutton-6mm",
      "id": "btn4",
      "top": -273.8,
      "left": 526,
      "rotate": 90,
      "attrs": { "color": "green", "xray": "1", "label": "Spare" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r1",
      "top": -207.8,
      "left": 325.55,
      "rotate": 270,
      "attrs": { "value": "10000" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r2",
      "top": -207.8,
      "left": 392.75,
      "rotate": 270,
      "attrs": { "value": "10000" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r3",
      "top": -207.8,
      "left": 440.75,
      "rotate": 270,
      "attrs": { "value": "10000" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r4",
      "top": -207.8,
      "left": 488.75,
      "rotate": 270,
      "attrs": { "value": "10000" }
    },
    {
      "type": "wokwi-buzzer",
      "id": "bz1",
      "top": -156.3,
      "left": 926.1,
      "rotate": 90,
      "attrs": { "volume": "0.1" }
    },
    {
      "type": "wokwi-buzzer",
      "id": "bz2",
      "top": -50.7,
      "left": 926.1,
      "rotate": 90,
      "attrs": { "volume": "0.1" }
    },
    {
      "type": "board-ssd1306",
      "id": "oled1",
      "top": 233.54,
      "left": 317.03,
      "attrs": { "i2cAddress": "0x3c" }
    },
    {
      "type": "wokwi-potentiometer",
      "id": "pot1",
      "top": 134.2,
      "left": 808.5,
      "rotate": 90,
      "attrs": {}
    },
    { "type": "chip-dfplayer", "id": "chip1", "top": -123.78, "left": 609.6, "attrs": {} },
    {
      "type": "wokwi-led",
      "id": "led1",
      "top": -291.6,
      "left": 800.6,
      "attrs": { "color": "red" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r5",
      "top": -196.8,
      "left": 796.25,
      "rotate": 90,
      "attrs": { "value": "220" }
    },
    { "type": "wokwi-slide-switch", "id": "sw2", "top": -274, "left": 588.7, "attrs": {} },
    {
      "type": "wokwi-text",
      "id": "text1",
      "top": -297.6,
      "left": 576,
      "attrs": { "text": "ᴍᴀɢᴀᴢɪɴᴇ" }
    }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "oled1:VCC", "esp:3V3", "orange", [ "h0.15", "v-28.8", "h-38.4" ] ],
    [ "oled1:SDA", "esp:6", "green", [ "v-96", "h-28.73" ] ],
    [ "oled1:SCL", "esp:7", "green", [ "v-115.2", "h-9.3" ] ],
    [ "btn1:1.r", "esp:GND.1", "black", [ "v116", "h134.4", "v297.6", "h-67.2" ] ],
    [ "btn2:1.r", "esp:GND.1", "black", [ "v116", "h76.8", "v297.6", "h-67.2" ] ],
    [ "btn1:2.r", "esp:2", "gold", [ "v173.6", "h182", "v192", "h-124.8" ] ],
    [ "btn2:2.r", "esp:3", "orange", [ "v164", "h134", "v211.2", "h-124.8" ] ],
    [ "pot1:VCC", "esp:3V3", "orange", [ "v-0.8", "h-518.4" ] ],
    [ "pot1:GND", "esp:GND.1", "black", [ "h0" ] ],
    [ "pot1:SIG", "esp:4", "magenta", [ "h0" ] ],
    [ "btn3:1.r", "esp:GND.1", "black", [ "v116", "h28.8", "v297.6", "h-67.2" ] ],
    [ "btn3:2.r", "esp:5", "cyan", [ "v154.4", "h95.6", "v230.4", "h-220.8" ] ],
    [ "chip1:GND", "esp:GND.1", "black", [ "h-86.4", "v220.8", "h-67.2" ] ],
    [ "chip1:VCC", "esp:5V", "red", [ "h-67.2", "v220.8", "h-96" ] ],
    [ "chip1:RX", "esp:20", "violet", [ "h0" ] ],
    [ "chip1:TX", "esp:21", "#8f4814", [ "h-28.8", "v-28.8", "h-240" ] ],
    [ "chip1:BUSY", "esp:10", "gray", [ "h21.01", "v259.2", "h-326.4" ] ],
    [ "bz1:1", "esp:GND.1", "black", [ "h-172.8", "v288", "h-288" ] ],
    [ "bz1:2", "esp:8", "red", [ "h-9.6", "v335.6", "h-508.8" ] ],
    [ "esp:9", "r5:2", "purple", [ "v0" ] ],
    [ "r5:1", "led1:A", "purple", [ "h0" ] ],
    [ "led1:C", "esp:GND.1", "black", [ "h-66.8", "v412.8", "h-288" ] ],
    [ "strip1:VDD", "esp:5V", "red", [ "h-19.2", "v499.2", "h192" ] ],
    [ "strip1:VSS", "esp:GND.1", "black", [ "v412", "h182.4" ] ],
    [ "strip1:DIN", "esp:11", "green", [ "h-9.6", "v441.2", "h153.6" ] ]
  ],
  "dependencies": {}
}
