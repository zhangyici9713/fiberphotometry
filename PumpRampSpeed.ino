// ========== 配置参数 ==========
#define DEVICE_ID   0x02     // 设备地址
#define SPEED_UNIT  0x01     // mm/min
#define END_BYTE    0x55     // 结束符 

// 时间控制
const uint16_t ACCEL_TIME = 60;  // 加速时间（秒）
const uint16_t HOLD_TIME  = 5;   // 保持时间（秒）

// 硬件引脚
const int BUTTON_PIN = 2;   // 按钮接D2（内部上拉）

// ========== 全局变量 ==========
uint8_t move_mode = 0x00;    // 泵状态：0x00停止，0x01正转
bool pumpStarted = false;    
unsigned long startTime;     
bool cycleCompleted = false; // 新增：周期完成标志

// ========== 初始化 ==========
void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  // 初始化时强制发送停止指令，确保泵复位
  move_mode = 0x00;   // 强制设为停止模式
  for (int i = 0; i < 3; i++) {
    sendPumpCommand(1); // 发送速度0
    delay(50);
  }
}

// ========== 主循环 ==========
void loop() {
  // 检测按钮触发（新增防误触逻辑）
  if (digitalRead(BUTTON_PIN) == LOW && !pumpStarted && !cycleCompleted) {
    delay(50); 
    if (digitalRead(BUTTON_PIN) == LOW) {
      startPump(); 
      cycleCompleted = false; // 重置周期标志
    }
  }

  // 检测串口指令（保持不变）
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if ((cmd == 'S' || cmd == 's') && !pumpStarted && !cycleCompleted) {
      startPump(); 
      Serial.println("Command: Pump Started"); 
    }
  }

  // 泵运行控制（增加周期完成检查）
  if (pumpStarted) {
    unsigned long elapsed = (millis() - startTime) / 1000; 
    uint16_t speed_val = 1;

    if (elapsed <= ACCEL_TIME) {           
      speed_val = map(elapsed, 0, ACCEL_TIME, 1, 1150);  //0-11.5mm/min
    } else if (elapsed <= ACCEL_TIME + HOLD_TIME) { 
      speed_val = 1150;
    } else {                                
      speed_val = 1;
      move_mode = 0x00;
      //连续发送3次停止指令
      for (int i = 0; i < 3; i++) {
        sendPumpCommand(1); 
        delay(50); // 间隔50ms防数据冲突
      }

      pumpStarted = false; 
      cycleCompleted = true;  // 标记周期完成
    }

    sendPumpCommand(speed_val); 
  }

  delay(50); 
}

// ========== 自定义函数 ==========
void startPump() {
  pumpStarted = true;
  move_mode = 0x01;       
  startTime = millis();    
}

// 发送指令函数（保持不变）
void sendPumpCommand(uint16_t speed) {
  uint8_t command[7] = {0xFF, DEVICE_ID, SPEED_UNIT, 
                       (uint8_t)(speed >> 8), (uint8_t)(speed & 0xFF),
                       move_mode, END_BYTE};
  Serial.write(command, sizeof(command)); 
}
