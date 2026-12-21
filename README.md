# Carro RC controlado por comando PS4 (ESP32)

Carro telecomandado construído de raiz, controlado por um comando de PS4
(DualShock 4) via Bluetooth, usando um ESP32 e uma ponte H MX1508.

## Funcionalidades
- R2 acelera (proporcional à pressão do gatilho)
- L2 trava e, com o carro parado, engata marcha-atrás
- Stick esquerdo controla a direção
- Paragem automática se o comando desligar

## Ligações
![Esquema de ligações](docs/esquema_ligações.png)

## Como funciona
1. O ESP32 emparelha com o comando por Bluetooth (biblioteca Bluepad32)
2. Lê os gatilhos e o analógico
3. Converte-os em sinais PWM para a ponte H, que alimenta os motores

A velocidade controla-se por PWM (5 kHz, 8 bits). A direção tem um
impulso inicial para vencer o atrito estático, depois baixa a potência.

## Software
- Arduino IDE com o pacote de placas **esp32_bluepad32**
- Upload a 115200 baud, placa "ESP32 Dev Module" (categoria Bluepad32)
- Código em `src/ps4_rc_car/ps4_rc_car.ino`

## Problemas encontrados e soluções
- **Flash corrompida / boot loop:** apagar a flash antes do upload
- **Motor sem força:** uma célula era insuficiente; passei a 2S
- **Motor de direção forte demais:** PWM reduzido com impulso inicial

## Melhorias futuras
- PCB com socket para o ESP32
- Carregador 2S com balanceamento
- Direção proporcional (servo)

## Autor
André | LinkedIn: www.linkedin.com/in/andre-marques-904997399
