<div align="center">

# Elevator Control Simulator

여러 대의 엘리베이터를 제어하고, 승객 배정 알고리즘에 따른 성능 차이를 비교하는 C++ 콘솔 시뮬레이터입니다.

![C++](https://img.shields.io/badge/C++-20-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Visual Studio](https://img.shields.io/badge/Visual%20Studio-5C2D91?style=flat-square)
![Windows](https://img.shields.io/badge/Windows-0078D6?style=flat-square)


<img src="docs/images/simulation.gif" width="700" alt="Simulation Preview">

</div>

## 프로젝트 소개

객체지향프로그래밍 수업의 기말 프로젝트로 개발한 엘리베이터 제어 시뮬레이터입니다.

실제 엘리베이터의 운행 과정을 객체지향적으로 모델링하고, 동일한 승객 호출 조건에서 네 가지 배정 알고리즘의 성능을 비교할 수 있도록 구현했습니다.

| 구분 | 내용 |
| --- | --- |
| 개발 형태 | 개인 프로젝트 |
| 개발 기간 | 2026.12 (약 1주) |
| 개발 언어 | C++20 |
| 개발 환경 | Visual Studio |
| 실행 환경 | Windows |

## 주요 기능

- 건물 층수, 엘리베이터 수, 정원 및 초기 위치 설정
- 승객별 등장 시각, 출발층 및 목적층 입력
- 네 가지 엘리베이터 배정 알고리즘 실행
- 엘리베이터 이동, 정지 및 승하차 과정 시뮬레이션
- 정원 초과에 따른 승객 재배정
- 알고리즘별 운행 통계 및 성능 비교
- 선택한 알고리즘의 콘솔 시각화 및 재생


## 시뮬레이션 규칙

### 기본 설정

| 항목 | 기본값 | 사용자 설정 가능 여부 |
| --- | --- | :---: |
| 건물 층수 | 20층 | O |
| 엘리베이터 수 | 3대 | O |
| 엘리베이터별 정원 | 10명 | O |
| 엘리베이터 초기 위치 | 1층 | O |
| 층간 이동 시간 | 1초 | X |
| 정지 시간 | 3초 | X |
| 승하차 소요 시간 | 인당 1초 | X |

### 시뮬레이션 진행 과정

1. 건물 및 엘리베이터의 초기 조건과 승객 정보를 입력합니다.
2. 각 배정 알고리즘에 동일한 초기 조건을 적용합니다.
3. 승객이 등장하면 배정 알고리즘에 따라 엘리베이터를 배정합니다.
4. 엘리베이터의 이동 및 승하차 과정을 시뮬레이션합니다.
5. 모든 승객이 목적층에 도착하거나 제한 시간에 도달하면 실행을 종료합니다.
6. 알고리즘별 통계를 비교하고 원하는 알고리즘을 선택하여 재생합니다.


## 엘리베이터 배정 알고리즘

| 알고리즘 | 배정 방식 |
| --- | --- |
| Round Robin | 엘리베이터를 순차적으로 배정 |
| Nearest Car | 승객의 출발층과 가장 가까운 엘리베이터를 배정 |
| Direction Aware | 엘리베이터의 이동 방향과 승객의 이동 방향, 층간 거리를 고려하여 배정 |
| Estimated Waiting Time | 승객의 예상 대기 시간이 가장 짧은 엘리베이터를 배정 |

### Round Robin

엘리베이터의 현재 위치나 운행 상태에 관계없이 정해진 순서에 따라
승객을 배정합니다. 다른 알고리즘의 성능을 비교하기 위한 기준으로 활용합니다.

### Nearest Car

각 엘리베이터의 현재 층과 승객의 출발층 사이의 거리를 계산하여
가장 가까운 엘리베이터를 배정합니다.

### Direction Aware

엘리베이터의 현재 이동 방향을 고려하여 다음과 같은 우선순위로 배정합니다.

1. 승객과 이동 방향이 같으며 진행 경로상에 승객이 있는 엘리베이터
2. 대기 중인 엘리베이터
3. 그 외의 엘리베이터

우선순위가 동일한 경우 승객의 출발층과 더 가까운 엘리베이터를 선택합니다.

### Estimated Waiting Time (EWT)

각 엘리베이터의 현재 운행 상태와 승객 정보를 복제한 뒤,
새로운 승객을 배정한 상황을 가정하여 별도의 시뮬레이션을 실행합니다.

기존 운행 로직을 활용해 이동, 정지, 승하차 및 정원 제한을 고려하고,
실제 운행 상태에 영향을 주지 않으면서 예상 대기 시간을 계산합니다.

이후 탑승 가능한 엘리베이터 중 예상 대기 시간이 가장 짧은
엘리베이터를 선택합니다.


## 객체지향 설계

### 클래스 다이어그램

![Class Diagram](docs/images/class-diagram.svg)

### 주요 클래스

| 클래스 | 역할 |
| --- | --- |
| `Simulation` | 시뮬레이션 진행 및 객체 간 상호작용 관리 |
| `Elevator` | 엘리베이터의 이동, 정지, 승하차 및 운행 상태 관리 |
| `Passenger` | 승객의 이동 상태 및 시간 정보 관리 |
| `ElevatorAssigner` | 엘리베이터 배정 알고리즘의 공통 인터페이스 정의 |
| `StatisticsAnalyzer` | 시뮬레이션 결과 분석 및 성능 비교 |
| `ConsoleRenderer` | 시뮬레이션 진행 상황의 콘솔 시각화 |
| `InputHandler` | 사용자 입력 처리 및 유효성 검증 |

### Strategy Pattern을 활용한 배정 알고리즘 분리

엘리베이터 배정 방식을 변경할 때마다 시뮬레이션의 핵심 로직을
수정해야 하는 문제를 방지하기 위해 배정 알고리즘을 별도의 클래스로 분리했습니다.

```mermaid
classDiagram
    class ElevatorAssigner {
        <<abstract>>
        +assignElevator() int
    }

    ElevatorAssigner <|-- RoundRobinAssigner
    ElevatorAssigner <|-- NearestCarAssigner
    ElevatorAssigner <|-- DirectionAwareAssigner
    ElevatorAssigner <|-- EstimatedWaitingTimeAssigner

    Simulation --> ElevatorAssigner
```

`Simulation`은 공통 인터페이스인 `ElevatorAssigner`를 통해
승객에게 엘리베이터를 배정합니다.

이를 통해 동일한 시뮬레이션 환경에서 배정 전략을 교체할 수 있으며,
새로운 알고리즘을 추가할 때 기존 시뮬레이션 로직의 변경을 최소화할 수 있습니다.


## 시뮬레이션 결과 및 성능 비교

### 평가 지표

동일한 승객 입력 데이터에 대해 네 가지 알고리즘을 각각 실행하고
다음 지표를 비교합니다.

| 평가 지표 | 설명 |
| --- | --- |
| Average Waiting Time | 승객 등장부터 탑승까지의 평균 대기 시간 |
| Average Riding Time | 승객 탑승부터 하차까지의 평균 탑승 시간 |
| Average Trip Time | 승객 등장부터 하차까지의 평균 소요 시간 |
| Total Distance | 모든 엘리베이터의 총 이동 거리 |

모든 승객의 이동을 완료한 알고리즘을 대상으로 다음 기준을
순서대로 적용하여 최적의 실행 결과를 선정합니다.

1. 총 대기 시간 최소화
2. 총 소요 시간 최소화
3. 총 이동 거리 최소화

모든 평가 기준이 동일한 경우 공동 1위로 표시합니다.

### 실행 결과 및 분석

기본 설정에서 12명의 승객을 대상으로 시뮬레이션을 실행했습니다.

![Performance Comparison](docs/images/comparison.png)

기본 설정에서 12명의 승객을 대상으로 시뮬레이션을 실행한 결과,
Direction Aware가 평균 대기 시간 15.83초로 가장 우수한 결과를 보였습니다.

반면 EWT는 평균 총 소요 시간이 34.42초로 가장 짧았으며,
Nearest Car는 총 이동 거리가 57층으로 가장 적었습니다.

이번 시나리오에서는 승객의 대기 시간, 목적층 도착까지의 소요 시간,
엘리베이터의 이동 거리 중 어떤 지표를 우선하는지에 따라
가장 적합한 배정 알고리즘이 달라지는 것을 확인했습니다.

<details>
<summary>성능 비교에 사용한 승객 입력 데이터 보기 (12명)</summary>

기본 설정에서 승객 수를 12명으로 입력한 후 아래 데이터를 사용하면
위의 성능 비교 결과를 재현할 수 있습니다.

```text
A 0 1 15
B 0 1 10
C 2 8 18
D 4 20 2
E 6 12 3
F 8 4 16
G 10 7 1
H 12 15 19
I 15 3 11
J 18 18 5
K 22 10 20
L 25 6 2
```

</details>


## 실행 방법

### 실행 파일 다운로드

[Windows x64 실행 파일 다운로드](https://github.com/Diapencil/elevator-simulator/releases/latest)

다운로드한 ElevatorControlSimulator.exe를 실행합니다.

### 소스 코드 빌드 및 실행

#### 개발 환경

- Windows
- Visual Studio (C++를 사용한 데스크톱 개발 워크로드)
- C++20
- MSVC v145

#### 빌드 방법

1. 저장소를 복제합니다.

   ```bash
   git clone https://github.com/Diapencil/elevator-simulator.git
   ```

2. Visual Studio에서 `OOPFinal.slnx`를 엽니다.
3. 프로젝트를 빌드한 후 실행합니다. (`Ctrl + F5`)

### 입력 방법

건물 층수, 엘리베이터 수, 정원 및 각 엘리베이터의 초기 위치를
순서대로 입력합니다. 기본값을 사용하려면 Enter를 누릅니다.

이후 승객 수를 입력하고 각 승객의 정보를 다음 형식으로 입력합니다.

```text
<승객 기호> <등장 시각> <출발층> <목적층>
```

승객 기호는 공백을 제외한 출력 가능한 ASCII 문자 1개를 사용하며,
각 승객에게 서로 다른 기호를 지정해야 합니다.
(예: A, a, 1, #, %, &)

#### 승객 입력 예시

```text
A 0 1 15
B 2 5 12
C 3 18 2
D 5 1 8
E 8 10 20
```

| 승객 | 등장 시각 | 출발층 | 목적층 |
| :---: | ---: | ---: | ---: |
| A | 0초 | 1층 | 15층 |
| B | 2초 | 5층 | 12층 |
| C | 3초 | 18층 | 2층 |
| D | 5초 | 1층 | 8층 |
| E | 8초 | 10층 | 20층 |

### 시뮬레이션 재생

알고리즘별 성능 비교가 완료되면 재생할 알고리즘과
화면 표시 모드를 선택할 수 있습니다.

| 입력 | 알고리즘 |
| :---: | --- |
| 1 | Round Robin |
| 2 | Nearest Car |
| 3 | Direction Aware |
| 4 | Estimated Waiting Time |
| 0 | 프로그램 종료 |

- `Basic` — 기본 운행 화면
- `Detailed` — 상세 운행 화면

<details>
<summary>Detailed 모드 실행 화면 보기</summary>

![Detailed Mode](docs/images/simulation_detailed.gif)

</details>


## 테스트

시뮬레이션의 동작과 예외 상황을 검증하기 위한 자동화 테스트를 구성했습니다.

- 기본 승객 이동 및 승하차 시간 검증
- 서로 다른 방향으로 이동하는 승객 처리
- 엘리베이터 만차 및 승객 재배정
- 단일 엘리베이터의 만차 상황 처리
- 정지 중 추가 호출 및 운행 방향 전환
- 예상 대기 시간 계산 검증
- 잘못된 사용자 입력 및 제한 시간 처리
- 다양한 승객 호출 조건에서의 시뮬레이션 검증

저장소 루트에서 PowerShell을 통해 테스트를 실행할 수 있습니다.

```powershell
.\tests\Run-Tests.ps1
```


## AI 활용

초기 객체지향 설계와 핵심 기능을 직접 구현한 후,
추가 기능 구현 및 기존 코드 개선 과정에서 생성형 AI를 활용했습니다.

주요 활용 범위는 다음과 같습니다.

- 기존 코드의 리팩토링
- 엘리베이터 운행 중 발생할 수 있는 예외 상황 처리
- 추가 기능 구현 및 테스트 코드 작성
