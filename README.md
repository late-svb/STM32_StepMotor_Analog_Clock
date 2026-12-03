# StepMotor 아날로그 시계 + 스톱워치 (StepMotor Analog Watch & StopWatch)

STM32F411RE와 스텝모터(28BYJ-48) 3개로 시·분·초 바늘을 직접 돌리는 아날로그 시계입니다. 기존 실습에서 LCD·FND에 숫자로만 보여 주던 시간을 실제 바늘의 움직임으로 표현하고, 지금까지 배운 주변장치(타이머 인터럽트, I2C, GPIO)를 하나의 시스템으로 묶는 것을 목표로 했습니다. 시계 모드는 DS3231 RTC의 현재 시각을, 스톱워치 모드는 경과 시간을 바늘로 보여 주며 LCD·FND·LED가 보조 표시를 맡습니다. 1초에 68.27 step이라는 정수가 아닌 이동량은 절대 위치 방식으로 계산해 오차가 쌓이지 않게 했습니다.

- **개인 프로젝트 (이도성):** HW 구성, 드라이버·애플리케이션 설계, 발표

> 📑 발표 자료: [StepMotor_Analog_Clock.pdf](docs/presentation/StepMotor_Analog_Clock.pdf) · 시연 영상: [demo.mp4](docs/presentation/demo.mp4)

[![시연 장면](docs/images/demo_scenes.jpg)](docs/presentation/demo.mp4)

## System Overview

[![HW 구조](docs/images/hw_architecture.png)](docs/images/hw_architecture.png)

### System Flow

1. **TIM4 (10 ms)** → 시계·스톱워치 시간 tick 증가
2. **DS3231 (I2C)** → 메인 루프에서 현재 시각(시·분·초, 날짜) 읽기
3. **Application** → 모드에 따라 시계 시각 또는 스톱워치 경과 시간을 선택
4. **MotorClock** → 시·분·초를 바늘별 목표 step 위치로 변환 (`target = sec × 4096 / 60`)
5. **TIM9 (1 ms)** → 바늘마다 현재 위치 ≠ 목표 위치이면 1 step 이동 (하프스텝 패턴 GPIO 출력)
6. **TIM3 (1 ms)** → FND 다이내믹 스캔, LED·LCD 보조 표시 갱신

## 주요 기능

| 모드 | 동작 | LED | FND | LCD |
| --- | --- | --- | --- | --- |
| Watch | DS3231 현재 시각에 맞춰 시·분·초 바늘 구동 | LED1 ON | 분 · 초 | 시·분·초 + 날짜 |
| StopWatch | 경과 시간에 맞춰 바늘 구동, Start/Stop/Clear | LED2 ON, RUN/STOP에 따라 LED3·LED4 | 분 일의 자리 · 초 · 1/100초 십의 자리 | 시계 + 스톱워치 시간 |

| 입력 | 핀 | 동작 |
| --- | --- | --- |
| BTN1 | PC0 | Watch ↔ StopWatch 모드 전환 |
| BTN2 | PC1 | 스톱워치 Start / Stop 토글 |
| BTN3 | PC3 | 스톱워치 Clear (바늘 0 위치 복귀) |

[![기능 설명](docs/images/function.png)](docs/images/function.png)

## 상태 머신

[![FSM Watch/StopWatch](docs/images/fsm_mode.png)](docs/images/fsm_mode.png)

[![FSM StopWatch 내부](docs/images/fsm_stopwatch.png)](docs/images/fsm_stopwatch.png)

## 구현 상세

### ① 스텝모터 하프스텝 구동

28BYJ-48을 ULN2003 드라이버를 거쳐 GPIO 4핀으로 제어합니다. 8상 하프스텝 패턴(`0x01, 0x03, 0x02, 0x06, 0x04, 0x0C, 0x08, 0x09`)을 순서대로 출력하며, 모터 구조체(`stepMotor_t`)에 포트·핀을 담아 같은 드라이버로 모터 3개를 구동합니다.

- 1회전 = 4096 step → 1 step ≈ 0.088°
- 초침·분침 1칸(6°) ≈ 68.27 step, 시침 1시간(30°) ≈ 341.33 step

[![하프스텝 구동](docs/images/stepmotor_halfstep.png)](docs/images/stepmotor_halfstep.png)

### ② 절대 위치 방식 바늘 제어

바늘마다 현재 위치(`cur`)와 목표 위치(`target`)를 두고, 목표는 매번 시간 값에서 새로 계산합니다. 이동량을 더해 가는 방식이 아니라서 소수점 오차가 누적되지 않습니다.

```c
void MotorClock_setTime(uint8_t hour, uint8_t min, uint8_t sec)
{
    needle_sec.target  = (uint32_t)sec * NEEDLE_STEPS_PER_REV / 60;
    needle_min.target  = (uint32_t)min * NEEDLE_STEPS_PER_REV / 60;
    needle_hour.target = ((uint32_t)hour % 12) * NEEDLE_STEPS_PER_REV / 12;
}
```

### ③ 모터 3개 동시 구동 (TIM9 1 ms)

`MotorClock_ISR()`이 1 ms마다 세 바늘을 차례로 확인해 목표와 다르면 1 step씩만 움직입니다. 한 번에 여러 step을 돌리는 blocking 방식 대신 tick마다 나눠 움직이므로 메인 루프와 표시 처리가 멈추지 않습니다. 바늘은 한 방향으로만 돌기 때문에 목표가 뒤쪽(예: Clear 후 0 위치)이면 한 바퀴를 돌아 도착합니다.

### ④ 시계 모드

메인 루프에서 DS3231 시각을 읽고 `MotorClock_setTime()`으로 바늘 목표를 갱신합니다. LCD에는 시·분·초와 날짜, FND에는 분·초를 표시합니다.

[![시계 모드 시퀀스](docs/images/seq_watch.png)](docs/images/seq_watch.png)

### ⑤ 스톱워치 모드

TIM4 10 ms tick에서 RUN 상태일 때만 1/100초를 증가시키고, 경과 시간을 같은 `MotorClock_setTime()`으로 넘겨 바늘이 경과 시간을 따라가게 합니다.

[![스톱워치 시퀀스](docs/images/seq_stopwatch.png)](docs/images/seq_stopwatch.png)

### ⑥ 모드 전환 시 바늘 보정

바늘이 이동하는 동안에도 시간이 흐르기 때문에, 이동 중에도 목표를 매 루프 다시 계산하고 ISR이 바뀐 목표를 계속 따라가게 했습니다.

[![모드 전환 시퀀스](docs/images/seq_mode_transition.png)](docs/images/seq_mode_transition.png)

## 트러블슈팅

### ① 초침이 한 바퀴마다 조금씩 밀림

- **현상:** 매초 68 step씩 이동하면 1바퀴(60초)에 16 step이 부족해 바늘이 점점 어긋남
- **원인:** 1초 이동량이 68.27 step으로 정수가 아님
- **해결:** 이동량을 더하지 않고 매번 `target = sec × 4096 / 60`로 절대 위치를 계산

| | Before | After |
| --- | --- | --- |
| 방식 | 매초 +68 step (상대 이동) | 시간 → 목표 위치 직접 계산 (절대 위치) |
| 오차 | 1바퀴마다 16 step 누적 | 누적 없음 |

### ② 모드 전환 후 바늘이 늦은 위치에 도착

- **현상:** 모드를 바꾸면 바늘이 이동하는 사이 시간이 흘러, 도착했을 때는 이미 늦은 위치를 가리킴
- **원인:** 전환 시점의 목표 위치 하나만 보고 이동
- **해결:** 이동 중에도 목표를 계속 재계산하고, ISR은 최신 목표를 1 step씩 추종

| | Before | After |
| --- | --- | --- |
| 목표 갱신 | 전환 순간 1회 | 이동 중 매 루프 |
| 도착 위치 | 이동 시간만큼 늦음 | 현재 시각과 일치 |

### ③ 모터 3개를 동시에 돌리면 다른 동작이 멈춤

- **현상:** 바늘 하나를 목표까지 한꺼번에 돌리면 그동안 다른 바늘과 표시가 멈춤
- **해결:** TIM9 1 ms tick마다 세 바늘을 1 step씩 나눠 움직이는 non-blocking 구조로 변경

## 하드웨어

### BOM

| 부품 | 모델/사양 | 수량 | 용도/인터페이스 |
| --- | --- | --- | --- |
| MCU 보드 | NUCLEO-F411RE (100 MHz) | 1 | 메인 제어 |
| 스텝모터 | 28BYJ-48 + ULN2003 드라이버 | 3 | 시·분·초 바늘 / GPIO 4핀씩 |
| RTC | DS3231 | 1 | 기준 시각 / I2C1 |
| LCD | 16×2 Character LCD (I2C) | 1 | 시각·날짜·스톱워치 표시 / I2C1 |
| FND | 4-digit 7-Segment | 1 | 숫자 시간 표시 / GPIO |
| 버튼 | Tact Switch | 3 | 모드, Start/Stop, Clear / GPIO 입력 |
| LED | - | 4 | 모드·상태 표시 / GPIO 출력 |
| 전원 모듈 | BM-102 (외부 5 V) | 1 | 모터 3개 전원, GND 공통 |

[![BOM](docs/images/bom.png)](docs/images/bom.png)

### Pin Map

| 기능 | 핀 | 설정 |
| --- | --- | --- |
| 초침 모터 IN1~IN4 | PA0, PA1, PA4, PB0 | GPIO Output |
| 분침 모터 IN1~IN4 | PC9, PC8, PC6, PC5 | GPIO Output |
| 시침 모터 IN1~IN4 | PC10, PC11, PC12, PD2 | GPIO Output |
| 버튼 BTN1 / BTN2 / BTN3 | PC0 / PC1 / PC3 | GPIO Input |
| LED1 / LED2 / LED3 / LED4 | PB15 / PB14 / PB13 / PC4 | GPIO Output |
| FND Digit D1~D4 | PA5, PB6, PC7, PA10 | GPIO Output |
| FND Segment A~G, DP | PA6, PA9, PB5, PB10, PA8, PA7, PB3, PB4 | GPIO Output |
| LCD · DS3231 | PB8 (SCL), PB9 (SDA) | I2C1, 100 kHz |

### Timer & Interrupt

| 타이머 | 설정 | 역할 |
| --- | --- | --- |
| TIM3 | PSC 100-1, ARR 1000-1 → 1 ms | 표시(`Disp_ISR`), FND 스캔 |
| TIM4 | PSC 1000-1, ARR 1000-1 → 10 ms | 시계·스톱워치 시간 tick |
| TIM9 | PSC 100-1, ARR 1000-1 → 1 ms | 바늘 3개 1 step 추종 (`MotorClock_ISR`) |

## 소프트웨어 구조

[![SW 구조](docs/images/sw_architecture.png)](docs/images/sw_architecture.png)

```
STM32_StepMotor_Analog_Clock/
├── 20261023_MotorClock.ioc
├── Core/
│   ├── Inc/
│   ├── Src/
│   │   ├── main.c
│   │   ├── ap/
│   │   │   ├── ap_main.c          # 모드 전환, 타이머 콜백
│   │   │   ├── MotorClock/        # 바늘 목표 계산·추종 (ClockNeedle)
│   │   │   ├── TimeClock/         # DS3231 기반 시계
│   │   │   ├── StopWatch/         # RUN/STOP/CLEAR
│   │   │   └── Display/           # LCD·FND·LED 표시
│   │   └── driver/
│   │       ├── StepMotor/  DS3231/  lcd/  fnd/  led/  button/
│   └── Startup/
├── Drivers/                       # STM32 HAL, CMSIS
├── STM32F411RETX_FLASH.ld
└── docs/
    ├── images/
    └── presentation/              # 발표 PDF, 시연 영상
```

## 결론 및 고찰

| 목표 | 결과 |
| --- | --- |
| 초침 1초 동기화 | 달성 |
| 시·분·초 모터 3개 동시 구동 | 달성 |
| Watch ↔ StopWatch 모드 전환 | 달성 |
| 모드 전환 시 바늘 보정 | 달성 |
| 전원 재인가 시 원점 자동 복귀 | 미달성 |

- 배운 점
  - 타이머 인터럽트 기반 non-blocking 실시간 제어
  - FSM으로 모드·상태를 나누니 기능 추가와 디버깅이 쉬워짐
  - 계층형 SW 구조(Application / Service / Driver)로 드라이버 재사용
- 개선 계획
  - 원점 센서(홀센서·리미트 스위치)로 자동 영점 맞추기
  - 전원 차단 시 바늘 위치를 Flash에 저장
  - 마이크로스텝 드라이버로 소음·진동 줄이기

## 빌드 및 실행

1. STM32CubeIDE에서 `File > Import > Existing Projects into Workspace`로 이 폴더를 불러옵니다.
2. 스텝모터 3개는 외부 5 V 전원(BM-102)에 연결하고 GND를 보드와 공통으로 묶습니다.
3. 빌드 후 NUCLEO-F411RE에 다운로드하면 시계 모드로 시작합니다.

## 개발 환경

NUCLEO-F411RE · STM32CubeMX / STM32CubeIDE · C (HAL)
