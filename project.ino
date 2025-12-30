#define M1A_PIN 26  // 모터 드라이버 M1A (정방향)
#define M1B_PIN 25  // 모터 드라이버 M1B (역방향)

int motorSpeed = 200;

enum State {
  IDLE,
  FORWARD,
  STOP_PHASE,
  REVERSE
};

State currentState = IDLE;
unsigned long stateStartTime = 0;

void setup() {
  Serial.begin(115200);
  
  // PWM 설정
  ledcAttach(M1A_PIN, 1000, 8);
  ledcAttach(M1B_PIN, 1000, 8);
  stopMotor();
  
  // 준비 완료 신호
  Serial.println("{\"type\":\"ready\"}");
}

void loop() {
  // 시리얼 명령 수신
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd == "INSPECT" && currentState == IDLE) {
      startInspection();
    } else if (cmd == "STOP") {
      stopInspection();
    }
  }
  
  // 점검 프로세스 실행
  updateInspection();
  
  // 상태 전송 (0.5초마다)
  static unsigned long lastStatusTime = 0;
  if (millis() - lastStatusTime >= 500) {
    sendStatus();
    lastStatusTime = millis();
  }
}

void startInspection() {
  currentState = FORWARD;
  stateStartTime = millis();
  forwardMotor();
  Serial.println("{\"type\":\"response\",\"status\":\"started\"}");
}

void stopInspection() {
  currentState = IDLE;
  stopMotor();
  Serial.println("{\"type\":\"response\",\"status\":\"stopped\"}");
}

void updateInspection() {
  if (currentState == IDLE) return;
  
  unsigned long elapsed = millis() - stateStartTime;
  
  switch (currentState) {
    case FORWARD:
      if (elapsed >= 5000) {
        currentState = STOP_PHASE;
        stateStartTime = millis();
        stopMotor();
      }
      break;
      
    case STOP_PHASE:
      if (elapsed >= 3000) {
        currentState = REVERSE;
        stateStartTime = millis();
        reverseMotor();
      }
      break;
      
    case REVERSE:
      if (elapsed >= 5000) {
        currentState = IDLE;
        stopMotor();
      }
      break;
  }
}

void sendStatus() {
  String state;
  unsigned long elapsed = 0;
  
  switch (currentState) {
    case IDLE:
      state = "idle";
      break;
    case FORWARD:
      state = "forward";
      elapsed = millis() - stateStartTime;
      break;
    case STOP_PHASE:
      state = "paused";
      elapsed = millis() - stateStartTime;
      break;
    case REVERSE:
      state = "reverse";
      elapsed = millis() - stateStartTime;
      break;
  }
  
  Serial.print("{\"type\":\"status\",\"state\":\"");
  Serial.print(state);
  Serial.print("\",\"elapsed\":");
  Serial.print(elapsed);
  Serial.println("}");
}

void stopMotor() {
  ledcWrite(M1A_PIN, 0);
  ledcWrite(M1B_PIN, 0);
}

void forwardMotor() {
  ledcWrite(M1A_PIN, motorSpeed);
  ledcWrite(M1B_PIN, 0);
}

void reverseMotor() {
  ledcWrite(M1A_PIN, 0);
  ledcWrite(M1B_PIN, motorSpeed);
}

