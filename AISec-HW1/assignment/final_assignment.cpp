#include <complex>
#include <iostream>
#include <random>
#include <vector>

#include "openfhe.h"

using namespace lbcrypto;
using namespace std;

const uint32_t RING_DIM = 16384;
const double TOL = 0.0001;

int main() {
    // 난수를 생성할 객체를 초기화, random_device 로 초기 시드 설정, 평문 입력 데이터를 무작위로 생성하기 위한 목적
    mt19937 gen(random_device{}());
    // -1 이상 1 미만 실수 uniform distribution 설정, 복소수의 실수부와 허수부를 생성하기 위한 균등분포 설정 - week2 p12
    uniform_real_distribution<double> dist(-1.0, 1.0);

    // 복소수 CKKS 파라미터 객체 선언, RNS 는 여러 모듈러에 대한 나머지를 이용한 수 표현방식을 말한다 - Week3 p17
    CCParams<CryptoContextCKKSRNS> parameters;
    // 다항식 환의 차원 설정, X^N + 1 에서 N - week2 p27, week4 p14
    parameters.SetRingDim(RING_DIM);
    // 모듈러스 체인 구성에 필요한 최대 곱셈 깊이를 지정한다. 최대 깊이가 2 - week3 p30
    parameters.SetMultiplicativeDepth(2);
    // scaling factor 약 2^40, 근사 연산의 정밀도 확보하기 위한 설정 - week3 p18
    parameters.SetScalingModSize(40);
    // 데이터 타입 복소수로 설정. 허수부를 유지하고 켤레 연산 수행하려고 함 - week4 p14
    parameters.SetCKKSDataType(COMPLEX);

    // 위에서 parameters 객체에 설정한 값으로 연산 환경 생성. Double CRT(정수 모듈러스 분해 RNS, 다항식 분해 NTT) 연산 속도 높이기 위해 사용 - week5 p2
    CryptoContext<DCRTPoly> cc = GenCryptoContext(parameters);
    // 생성한 암호 연산 환경에서 필요 기능들 활성화. Public Key Encryption 공개키 암호화 복호화 및 키 생성 기능 - week3 p10
    cc->Enable(PKE);
    // 생성한 암호 연산 환경에서 필요 기능들 활성화. Key Switching. 암호문끼리 곱셈할때 s^2항 생기는것 relinearization 했었다, 회전과 켤레 연산에도 필요 - week3 p24
    cc->Enable(KEYSWITCH);
    // 생성한 암호 연산 환경에서 필요 기능들 활성화. Leveled Somewhat Homomorphic Encryption, 제한된 깊이의 덧셈과 곱셈 지원하고 필요한 최대 연산 깊이를 미리 정해서 지원, 위에서 곱셈깊이 2로 정했다 - week3 14p
    cc->Enable(LEVELEDSHE);

    // sk=s, pk=(b,a), b=-as+e 공개키 비밀키 한 쌍을 생성해서 kp에 저장 - week3 p17
    KeyPair<DCRTPoly> kp = cc->KeyGen();
    // secretKey 이용해서 곱셈 연산 위해 eval key 를 생성, 곱셈 후 relinearization 위한 키 - week3 p29
    cc->EvalMultKeyGen(kp.secretKey);
    // secretKey 이용해서 회전 연산 위해 eval key 를 생성, 한칸 회전키만 사용해도 되지만 좌우 1-5칸 상황에 대해 회전키를 각각 생성하는 코드 (메모리를 더 쓰는대신 연산속도에서 이득) - week4 p25
    cc->EvalRotateKeyGen(kp.secretKey, {1, 2, 3, 4, 5, -1, -2, -3, -4, -5});

    // X^(2N-1) = X^(-1) = -X^(N-1) 이다. 켤레 연산에 사용할 치환 인덱스 계산 - week4 p22
    uint32_t indexConj = 2 * cc->GetRingDimension() - 1;
    // secretKey 이용해서 켤레 연산 위해 eval key 를 생성 - week4 p28
    cc->EvalAutomorphismKeyGen(kp.secretKey, {indexConj});
    // 키를 식별하는 태그를 가져와서, 해당 태그에 연결된 치환 연산에 필요한 평가 키 목록을 가져오고, 가져온 키 맵을 저장 - week4 p28
    auto conjKeyMap = cc->GetEvalAutomorphismKeyMap(kp.secretKey->GetKeyTag());

    // 다항식 환의 차원은 N 이지만, 인코딩 가능한 복소수 개수는 N/2개고 나머지는 켤레가 된다 - week4 p14
    uint32_t n = cc->GetRingDimension() / 2;
    // 암호화할 입력 데이터를 저장하기 위해 크기 N/2인 복소수 벡터 두 개 선언 - week4 p14
    vector<complex<double>> x(n), y(n);
    // 모든 슬롯에 입력 데이터를 채우기 위해 N/2개 슬롯 순회 - week4 p14
    for (uint32_t i = 0; i < n; i++) {
        // 암호화할 평문 데이터 x 무작위로 생성. 복소수라서 실수부와 허수부 각각 생성 - week4 p9
        x[i] = complex<double>(dist(gen), dist(gen));
        // 암호화할 평문 데이터 y 무작위로 생성. 복소수라서 실수부와 허수부 각각 생성 - week4 p9
        y[i] = complex<double>(dist(gen), dist(gen));
    }

    // 복소수 벡터 하나를 평문 다항식으로 변환, Canonical Encoding으로 각 원소를 다항식의 특정 지점에서의 함숫값으로 대응시켜서 슬롯별 덧셈과 곱셈 가능하게 함 - week4 p14
    Plaintext pt_x = cc->MakeCKKSPackedPlaintext(x);
    // 복소수 벡터 하나를 평문 다항식으로 변환, Canonical Encoding으로 각 원소를 다항식의 특정 지점에서의 함숫값으로 대응시켜서 슬롯별 덧셈과 곱셈 가능하게 함 - week4 p14
    Plaintext pt_y = cc->MakeCKKSPackedPlaintext(y);
    // ct = r * (b,a) + (e_0, e_1) + (delta m, 0), 공개키로 인코딩된 평문 pt_x를 암호화하여 동형 연산에 사용할 ct_x 생성 - week3 p17
    Ciphertext<DCRTPoly> ct_x = cc->Encrypt(kp.publicKey, pt_x);
    // 동일한 공개키로 pt_y를 암호화하여 ct_y 생성 - week3 p17
    Ciphertext<DCRTPoly> ct_y = cc->Encrypt(kp.publicKey, pt_y);

    // 원본 암호문 ct_x를 복사해 연산 결과를 저장할 ct_res 초기화
    Ciphertext<DCRTPoly> ct_res = ct_x->Clone();
    // f(x, y)[i] = (x[i] + y[i]) * (x[(i + 2) % n] - conj(y[i]))
    auto ct_sum = cc->EvalAdd(ct_x, ct_y);
    auto ct_rot_x = cc->EvalRotate(ct_x, 2);
    auto ct_conj_y = cc->EvalAutomorphism(ct_y, indexConj, conjKeyMap);
    auto ct_diff = cc->EvalSub(ct_rot_x, ct_conj_y);
    ct_res = cc->EvalMult(ct_sum, ct_diff);

    vector<complex<double>> expected(n);
    for (uint32_t i = 0; i < n; i++) {
        expected[i] = (x[i] + y[i]) * (x[(i + 2) % n] - std::conj(y[i]));
    }

    Plaintext pt_res;
    cc->Decrypt(kp.secretKey, ct_res, &pt_res);
    pt_res->SetLength(n);
    vector<complex<double>> res = pt_res->GetCKKSPackedValue();

    double max_err = 0;
    for (uint32_t i = 0; i < n; i++) {
        max_err = max(max_err, abs(expected[i] - res[i]));
    }

    cout << "slot | expected | decrypted" << endl;
    for (uint32_t i = 0; i < 4; i++) {
        cout << i << " | " << expected[i] << " | " << res[i] << endl;
    }
    cout << "max error over " << n << " slots : " << max_err << endl;

    bool ispass = max_err <= TOL;
    for (uint32_t i = 0; i < n && !ispass; i++) {
        if (abs(expected[i] - res[i]) > TOL) {
            cout << "Wrong at " << i << " : " << expected[i] << " vs " << res[i] << endl;
            break;
        }
    }
    cout << "Result : " << (ispass ? "PASS" : "FAIL") << endl;
    return 0;
}
