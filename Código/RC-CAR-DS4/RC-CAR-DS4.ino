/*
 * Carro RC controlado por comando PS4 (DualShock 4) com ESP32
 * Biblioteca: Bluepad32 | Driver: MX1508
 *
 * Controlo:
 *   R2           -> acelerar (proporcional)
 *   L2           -> travar; se já parado, marcha-atrás
 *   Stick esq. X -> direção (esquerda/direita)
 */
#include <Bluepad32.h>

// --- Pinos (ESP32 -> MX1508) ---
#define TRAC_FWD  18   // INT1: tração, frente
#define TRAC_BWD  19   // INT2: tração, trás
#define DIR_LEFT  21   // INT3: direção, esquerda
#define DIR_RIGHT 23   // INT4: direção, direita

// --- Canais PWM do ESP32 ---
#define CH_TRAC_FWD  0
#define CH_TRAC_BWD  1
#define CH_DIR_LEFT  2
#define CH_DIR_RIGHT 3

#define PWM_FREQ 5000  // 5 kHz
#define PWM_RES  8     // 8 bits: valores 0-255

// --- Afinação ---
#define STEER_DEADZONE   150  // zona morta do stick
#define TRIGGER_DEADZONE 50   // zona morta dos gatilhos
#define STEER_POWER      120  // potência da direção após o arranque
#define STEER_KICK_POWER 255  // impulso inicial (vence o atrito estático)
#define STEER_KICK_TIME  100  // duração do impulso (ms)

// --- Inverter sentidos sem mexer nos fios ---
#define INVERT_TRACTION false
#define INVERT_STEERING false

ControllerPtr myController;
int currentSpeed = 0;           // -255 (trás) a 255 (frente)
int steerState = 0;             // 0 = centro, 1 = esquerda, 2 = direita
unsigned long steerStartTime = 0;

void stopAll() {
  currentSpeed = 0;
  steerState = 0;
  ledcWrite(CH_TRAC_FWD, 0);
  ledcWrite(CH_TRAC_BWD, 0);
  ledcWrite(CH_DIR_LEFT, 0);
  ledcWrite(CH_DIR_RIGHT, 0);
}

void onConnectedController(ControllerPtr ctl) {
  Serial.println("Comando ligado!");
  myController = ctl;
}

void onDisconnectedController(ControllerPtr ctl) {
  Serial.println("Comando desligado!");
  myController = nullptr;
  stopAll();   // segurança: não deixar o carro a andar sozinho
}

void applyTraction(int speed) {
  if (INVERT_TRACTION) speed = -speed;
  speed = constrain(speed, -255, 255);
  if (speed >= 0) {
    ledcWrite(CH_TRAC_FWD, speed);
    ledcWrite(CH_TRAC_BWD, 0);
  } else {
    ledcWrite(CH_TRAC_FWD, 0);
    ledcWrite(CH_TRAC_BWD, -speed);
  }
}

void setSteering(int x) {
  if (INVERT_STEERING) x = -x;

  int newState = 0;
  if (x < -STEER_DEADZONE) newState = 1;
  else if (x > STEER_DEADZONE) newState = 2;

  // Começou a virar agora: marca o início do impulso
  if (newState != 0 && steerState == 0) steerStartTime = millis();
  steerState = newState;

  int power = STEER_POWER;
  if (steerState != 0 && (millis() - steerStartTime < STEER_KICK_TIME)) {
    power = STEER_KICK_POWER;
  }

  ledcWrite(CH_DIR_LEFT,  steerState == 1 ? power : 0);
  ledcWrite(CH_DIR_RIGHT, steerState == 2 ? power : 0);
}

void setup() {
  Serial.begin(115200);

  ledcSetup(CH_TRAC_FWD,  PWM_FREQ, PWM_RES);
  ledcSetup(CH_TRAC_BWD,  PWM_FREQ, PWM_RES);
  ledcSetup(CH_DIR_LEFT,  PWM_FREQ, PWM_RES);
  ledcSetup(CH_DIR_RIGHT, PWM_FREQ, PWM_RES);

  ledcAttachPin(TRAC_FWD,  CH_TRAC_FWD);
  ledcAttachPin(TRAC_BWD,  CH_TRAC_BWD);
  ledcAttachPin(DIR_LEFT,  CH_DIR_LEFT);
  ledcAttachPin(DIR_RIGHT, CH_DIR_RIGHT);

  BP32.setup(&onConnectedController, &onDisconnectedController);
}

void loop() {
  BP32.update();

  if (myController && myController->isConnected()) {
    int steer = myController->axisX();
    int r2 = myController->throttle();  // 0-1023
    int l2 = myController->brake();     // 0-1023

    setSteering(steer);

    bool r2Pressed = r2 > TRIGGER_DEADZONE;
    bool l2Pressed = l2 > TRIGGER_DEADZONE;

    if (r2Pressed) {
      currentSpeed = map(r2, 0, 1023, 0, 255);
    } else if (l2Pressed) {
      if (currentSpeed > 0) currentSpeed = 0;                  // trava
      else currentSpeed = -map(l2, 0, 1023, 0, 255);           // marcha-atrás
    } else {
      currentSpeed = 0;
    }

    applyTraction(currentSpeed);
  }
  delay(10);
}