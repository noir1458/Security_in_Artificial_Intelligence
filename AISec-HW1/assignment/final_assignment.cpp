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
    mt19937 gen(random_device{}());
    uniform_real_distribution<double> dist(-1.0, 1.0);

    CCParams<CryptoContextCKKSRNS> parameters;
    parameters.SetRingDim(RING_DIM);
    parameters.SetMultiplicativeDepth(2);
    parameters.SetScalingModSize(40);
    parameters.SetCKKSDataType(COMPLEX);

    CryptoContext<DCRTPoly> cc = GenCryptoContext(parameters);
    cc->Enable(PKE);
    cc->Enable(KEYSWITCH);
    cc->Enable(LEVELEDSHE);

    KeyPair<DCRTPoly> kp = cc->KeyGen();
    cc->EvalMultKeyGen(kp.secretKey);
    cc->EvalRotateKeyGen(kp.secretKey, {1, 2, 3, 4, 5, -1, -2, -3, -4, -5});

    uint32_t indexConj = 2 * cc->GetRingDimension() - 1;
    cc->EvalAutomorphismKeyGen(kp.secretKey, {indexConj});
    auto conjKeyMap = cc->GetEvalAutomorphismKeyMap(kp.secretKey->GetKeyTag());

    uint32_t n = cc->GetRingDimension() / 2;
    vector<complex<double>> x(n), y(n);
    for (uint32_t i = 0; i < n; i++) {
        x[i] = complex<double>(dist(gen), dist(gen));
        y[i] = complex<double>(dist(gen), dist(gen));
    }

    Plaintext pt_x = cc->MakeCKKSPackedPlaintext(x);
    Plaintext pt_y = cc->MakeCKKSPackedPlaintext(y);
    Ciphertext<DCRTPoly> ct_x = cc->Encrypt(kp.publicKey, pt_x);
    Ciphertext<DCRTPoly> ct_y = cc->Encrypt(kp.publicKey, pt_y);

    Ciphertext<DCRTPoly> ct_res = ct_x->Clone();




    vector<complex<double>> expected(n);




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
