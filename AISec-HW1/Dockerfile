# 인공지능보안 과제 1 실습 환경 (OpenFHE v1.6.1, Ubuntu 24.04)
FROM ubuntu:24.04
ARG DEBIAN_FRONTEND=noninteractive

# OpenFHE 버전 고정: 학생마다 같은 라이브러리로 빌드되도록 함
# v1.3.0 이상이어야 CKKS 복소수 연산(켤레 포함)이 동작함
ARG OPENFHE_VERSION=v1.6.1
# OpenFHE 빌드 병렬 작업 수. 메모리가 부족하면 --build-arg BUILD_JOBS=2 로 낮추세요
ARG BUILD_JOBS=0

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake git ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# OpenFHE 빌드·설치 (예제·테스트·벤치마크는 빌드하지 않음)
WORKDIR /opt
RUN git clone --depth 1 --branch ${OPENFHE_VERSION} \
        https://github.com/openfheorg/openfhe-development.git openfhe \
 && mkdir -p openfhe/build && cd openfhe/build \
 && cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED=ON \
          -DBUILD_EXAMPLES=OFF -DBUILD_UNITTESTS=OFF -DBUILD_BENCHMARKS=OFF \
          -DCMAKE_INSTALL_PREFIX=/usr/local .. \
 && if [ "${BUILD_JOBS}" -gt 0 ]; then JOBS=${BUILD_JOBS}; else JOBS=$(nproc); fi \
 && make -j"$JOBS" && make install && ldconfig \
 && cd /opt && rm -rf openfhe

# 과제 코드: 외부 저장소가 아니라 이 폴더의 assignment/ 를 이미지에 넣음
# (실행할 때 -v 로 같은 폴더를 마운트하면 내 컴퓨터의 파일이 이 내용을 덮어씀)
WORKDIR /root/assignment
COPY assignment/ /root/assignment/

CMD ["/bin/bash"]
