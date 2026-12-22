# 인공지능보안 · 과제 1 동형암호 실습

OpenFHE의 CKKS 방식으로 두 복소수 벡터에 같은 함수를 적용한다. 암호문으로 계산한 뒤 복호화한 값과 평문으로 계산한 값을 8,192개 슬롯에서 비교한다. 최대 절대 오차가 `0.0001` 이하면 `Result : PASS`가 출력된다.

수정할 파일은 [final_assignment.cpp](AISec-HW1/assignment/final_assignment.cpp) 하나다. 배포된 초기 코드에서는 두 구현 영역이 비어 있어 `Result : FAIL`이 정상이다.

## 실행 방법

Docker Desktop 또는 Docker Engine을 실행한다. 실습 이미지에는 Ubuntu 24.04와 OpenFHE v1.6.1이 설치되며, CMake는 C++17로 과제 코드를 빌드한다.

### 1. 이미지 빌드

저장소 최상위 폴더에서 다음 명령을 한 번 실행한다.

```sh
docker build -t ai-sec-hw1 ./AISec-HW1
```

OpenFHE를 소스에서 빌드하므로 처음에는 시간이 걸린다. 메모리 부족으로 중단되면 `docker build --build-arg BUILD_JOBS=2 -t ai-sec-hw1 ./AISec-HW1`로 다시 빌드한다.

### 2. 컴파일 및 실행

macOS 또는 Linux에서는 저장소 최상위 폴더에서 아래 명령을 실행한다. 로컬의 `assignment` 폴더가 컨테이너의 작업 디렉터리에 연결된다. 코드를 수정한 뒤에는 이 명령만 다시 실행하면 된다.

```sh
docker run --rm \
  -v "$(pwd)/AISec-HW1/assignment:/root/assignment" \
  ai-sec-hw1 bash -c 'cmake -S . -B build && cmake --build build && ./build/final_assignment'
```

매번 입력이 달라진다. 처음 네 슬롯의 출력과 전체 슬롯의 최대 오차를 확인한다. 실패하면 `Wrong at`에 표시된 첫 번째 오류 슬롯에서 회전 방향과 켤레 연산을 대조한다.

## 구현 범위

| 구간 | 작성할 내용 |
| --- | --- |
| Task 1-A | `ct_x->Clone()` 다음 빈칸의 첫 줄에 함수식을 주석으로 쓰고 암호문 연산 결과를 `ct_res`에 저장한다. |
| Task 1-B | `expected(n)` 선언 다음 빈칸에서 같은 함수를 평문으로 계산해 모든 `expected[i]`에 저장한다. |
| Task 2 | `main()` 시작 다음 줄부터 `ct_res` 선언까지 코드가 있는 각 줄에 동작, CKKS에서 필요한 이유, 관련 강의자료 페이지를 `//` 주석으로 적는다. |

- 덧셈, 뺄셈, 곱셈, 회전, 켤레가 각각 결과에 실제로 영향을 주어야 한다.
- 곱셈 깊이는 상수 곱을 포함해 최대 2다. 회전 키는 좌우 1~5칸에만 제공된다. 양수는 왼쪽 회전이며 인덱스는 순환한다.
- 1-A에서는 비밀키, 암호화·복호화 함수, 평문 입력 `x`와 `y`, 정답 벡터 `expected`를 사용할 수 없다.
- 두 빈칸 밖에서는 주석만 추가한다. 채점 시 원본 템플릿에 두 구현 영역만 옮겨 실행한다.

## 제출

2026년 12월 24일 목요일 23:59까지 C++ 파일 하나를 제출한다. 수업 제출 페이지의 파일명 안내에 따라 복사본을 `hw1_이름_학번.cpp`로 저장한다. 빌드에 사용하는 원본 파일명은 유지한다.
