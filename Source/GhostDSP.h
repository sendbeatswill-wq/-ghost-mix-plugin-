// GhostDSP.h — núcleo DSP do Ghost Mix por Descrição.
// C++ puro, sem dependência nenhuma: compila e testa em qualquer lugar,
// e é o mesmo código que roda dentro do plugin VST3 no FL Studio.
//
// Cadeia: highpass -> de-esser -> EQ (grave/brilho/presença) ->
//         compressor (colada/punch) -> saturação leve -> reverb -> limiter
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ghost {

// kPi não existe no MSVC sem _USE_MATH_DEFINES — constante própria,
// pra compilar igual no Windows (build do GitHub) e no Linux.
constexpr double kPi = 3.14159265358979323846;

struct Params {
    float colada     = 0.5f;  // 0..1 compressão + presença (voz abraçada)
    float grave      = 0.3f;  // 0..1 gravezão/peso
    float brilho     = 0.3f;  // 0..1 brilho/presença no agudo
    float reverb     = 0.25f; // 0..1 quantidade de ambiente
    float sibilancia = 0.5f;  // 0..1 força do de-esser
    float punch      = 0.3f;  // 0..1 transiente + saturação
    float saidaDb    = 0.0f;  // ganho de saída
    bool  seco       = false; // true = zero reverb, independente do knob
};

// --- biquad RBJ -------------------------------------------------------------
struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    void reset() { x1 = x2 = y1 = y2 = 0; }
    float process(float x) {
        double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = x; y2 = y1; y1 = y;
        return (float)y;
    }
    void highpass(double sr, double f, double q = 0.707) {
        double w = 2 * kPi * f / sr, cw = std::cos(w), alpha = std::sin(w) / (2 * q);
        double a0 = 1 + alpha;
        b0 = (1 + cw) / 2 / a0; b1 = -(1 + cw) / a0; b2 = (1 + cw) / 2 / a0;
        a1 = -2 * cw / a0; a2 = (1 - alpha) / a0;
    }
    void lowshelf(double sr, double f, double gainDb) {
        double A = std::pow(10.0, gainDb / 40), w = 2 * kPi * f / sr;
        double cw = std::cos(w), alpha = std::sin(w) / 2 * std::sqrt(2.0);
        double sq = 2 * std::sqrt(A) * alpha, a0 = (A + 1) + (A - 1) * cw + sq;
        b0 = A * ((A + 1) - (A - 1) * cw + sq) / a0;
        b1 = 2 * A * ((A - 1) - (A + 1) * cw) / a0;
        b2 = A * ((A + 1) - (A - 1) * cw - sq) / a0;
        a1 = -2 * ((A - 1) + (A + 1) * cw) / a0;
        a2 = ((A + 1) + (A - 1) * cw - sq) / a0;
    }
    void highshelf(double sr, double f, double gainDb) {
        double A = std::pow(10.0, gainDb / 40), w = 2 * kPi * f / sr;
        double cw = std::cos(w), alpha = std::sin(w) / 2 * std::sqrt(2.0);
        double sq = 2 * std::sqrt(A) * alpha, a0 = (A + 1) - (A - 1) * cw + sq;
        b0 = A * ((A + 1) + (A - 1) * cw + sq) / a0;
        b1 = -2 * A * ((A - 1) + (A + 1) * cw) / a0;
        b2 = A * ((A + 1) + (A - 1) * cw - sq) / a0;
        a1 = 2 * ((A - 1) - (A + 1) * cw) / a0;
        a2 = ((A + 1) - (A - 1) * cw - sq) / a0;
    }
    void peaking(double sr, double f, double q, double gainDb) {
        double A = std::pow(10.0, gainDb / 40), w = 2 * kPi * f / sr;
        double cw = std::cos(w), alpha = std::sin(w) / (2 * q);
        double a0 = 1 + alpha / A;
        b0 = (1 + alpha * A) / a0; b1 = -2 * cw / a0; b2 = (1 - alpha * A) / a0;
        a1 = -2 * cw / a0; a2 = (1 - alpha / A) / a0;
    }
};

// --- reverb Schroeder simples (4 combs + 2 allpass por canal) --------------
struct Reverb {
    struct Comb {
        std::vector<float> buf; size_t idx = 0; float lp = 0;
        void init(size_t n) { buf.assign(n, 0.0f); idx = 0; lp = 0; }
        float process(float x, float feedback, float damp) {
            float y = buf[idx];
            lp = y * (1 - damp) + lp * damp;
            buf[idx] = x + lp * feedback;
            idx = (idx + 1) % buf.size();
            return y;
        }
    };
    struct Allpass {
        std::vector<float> buf; size_t idx = 0;
        void init(size_t n) { buf.assign(n, 0.0f); idx = 0; }
        float process(float x, float g) {
            float y = buf[idx];
            float out = -g * x + y;
            buf[idx] = x + y * g;
            idx = (idx + 1) % buf.size();
            return out;
        }
    };
    Comb combs[2][4];
    Allpass aps[2][2];
    void prepare(double sr) {
        const int base[4] = {1116, 1188, 1277, 1356};
        const int apBase[2] = {556, 441};
        double escala = sr / 44100.0;
        for (int ch = 0; ch < 2; ++ch) {
            for (int i = 0; i < 4; ++i)
                combs[ch][i].init((size_t)(base[i] * escala) + (ch ? 23 : 0));
            for (int i = 0; i < 2; ++i)
                aps[ch][i].init((size_t)(apBase[i] * escala) + (ch ? 17 : 0));
        }
    }
    float process(int ch, float x) {
        float soma = 0;
        for (auto& c : combs[ch]) soma += c.process(x, 0.84f, 0.25f);
        float y = soma * 0.25f;
        for (auto& a : aps[ch]) y = a.process(y, 0.5f);
        return y;
    }
};

// --- processador principal ---------------------------------------------------
class GhostMix {
public:
    void prepare(double sampleRate) {
        sr = sampleRate;
        reverb.prepare(sr);
        for (int ch = 0; ch < 2; ++ch) {
            hp[ch].reset(); hpDetector[ch].reset();
            graveShelf[ch].reset(); corpo[ch].reset();
            brilhoShelf[ch].reset(); presenca[ch].reset();
        }
        envComp = envDeess[0] = envDeess[1] = envLimiter = 0;
        atualizarCoeficientes();
    }

    void setParams(const Params& p) {
        params = p;
        atualizarCoeficientes();
    }
    const Params& getParams() const { return params; }

    // Processa um bloco estéreo (canais separados, in-place).
    void process(float* esquerda, float* direita, int numSamples) {
        float* canais[2] = {esquerda, direita};
        const float wet = params.seco ? 0.0f : params.reverb * 0.45f;
        const float ganhoSaida = std::pow(10.0f, params.saidaDb / 20.0f);
        // compressor: colada aperta, punch deixa o transiente passar
        const float limiar = 0.22f - 0.14f * params.colada;         // 0.22..0.08
        const float ratio  = 2.0f + 3.0f * params.colada + 1.5f * params.punch;
        const float ataque = std::exp(-1.0f / (sr * (0.004f + 0.03f * params.punch)));
        const float release = std::exp(-1.0f / (sr * 0.18f));
        const float makeup = 1.0f + 1.1f * params.colada;

        for (int i = 0; i < numSamples; ++i) {
            float x[2] = {canais[0][i], canais[1][i]};

            for (int ch = 0; ch < 2; ++ch) {
                x[ch] = hp[ch].process(x[ch]);
                // de-esser: detecta energia aguda e subtrai parte dela
                float agudo = hpDetector[ch].process(x[ch]);
                float nivel = std::abs(agudo);
                float coef = nivel > envDeess[ch] ? 0.35f : 0.02f;
                envDeess[ch] += coef * (nivel - envDeess[ch]);
                float reducao = std::clamp((envDeess[ch] - 0.04f) * 6.0f, 0.0f, 0.85f)
                                * params.sibilancia;
                x[ch] -= reducao * agudo;
                // EQ por intenção
                x[ch] = graveShelf[ch].process(x[ch]);
                x[ch] = corpo[ch].process(x[ch]);
                x[ch] = brilhoShelf[ch].process(x[ch]);
                x[ch] = presenca[ch].process(x[ch]);
            }

            // compressor linkado (mesmo ganho nos dois canais)
            float nivel = std::max(std::abs(x[0]), std::abs(x[1]));
            float coef = nivel > envComp ? (1 - ataque) : (1 - release);
            envComp += coef * (nivel - envComp);
            float ganho = makeup;
            if (envComp > limiar)
                ganho *= std::pow(envComp / limiar, 1.0f / ratio - 1.0f);

            for (int ch = 0; ch < 2; ++ch) {
                float y = x[ch] * ganho;
                if (params.punch > 0.02f)  // saturação leve do punch
                    y = std::tanh(y * (1.0f + 0.7f * params.punch))
                        / (1.0f + 0.35f * params.punch);
                if (wet > 0.001f)
                    y = y * (1 - wet * 0.6f) + reverb.process(ch, y) * wet;
                canais[ch][i] = y * ganhoSaida;
            }

            // limiter de teto -1 dB (0.89), ganho suave
            float pico = std::max(std::abs(canais[0][i]), std::abs(canais[1][i]));
            envLimiter = std::max(pico, envLimiter * 0.9995f);
            if (envLimiter > 0.89f) {
                float g = 0.89f / envLimiter;
                canais[0][i] *= g;
                canais[1][i] *= g;
            }
        }
    }

private:
    void atualizarCoeficientes() {
        for (int ch = 0; ch < 2; ++ch) {
            hp[ch].highpass(sr, 70);
            hpDetector[ch].highpass(sr, 6000);
            graveShelf[ch].lowshelf(sr, 120, 6.0 * params.grave);
            corpo[ch].peaking(sr, 220, 1.0, 2.5 * params.grave);
            brilhoShelf[ch].highshelf(sr, 8000, 5.0 * params.brilho);
            presenca[ch].peaking(sr, 3500, 1.0, 3.5 * params.colada);
        }
    }
    double sr = 48000;
    Params params;
    Biquad hp[2], hpDetector[2], graveShelf[2], corpo[2], brilhoShelf[2], presenca[2];
    Reverb reverb;
    float envComp = 0, envDeess[2] = {0, 0}, envLimiter = 0;
};

} // namespace ghost
