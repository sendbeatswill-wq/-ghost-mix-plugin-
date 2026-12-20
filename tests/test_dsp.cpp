// Teste do núcleo DSP + parser de intenções (compila e roda em qualquer OS).
// Gera "voz" sintética, aplica duas descrições opostas e mede RMS/pico.
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include "../Source/IntentParser.h"

static void medir(const char* nome, const std::vector<float>& l,
                  const std::vector<float>& r) {
    double soma = 0; float pico = 0;
    for (size_t i = 0; i < l.size(); ++i) {
        soma += (double)l[i] * l[i] + (double)r[i] * r[i];
        pico = std::max(pico, std::max(std::abs(l[i]), std::abs(r[i])));
    }
    double rms = std::sqrt(soma / (2.0 * l.size()));
    std::printf("%-28s RMS %6.1f dBFS · pico %6.1f dBFS\n", nome,
                20 * std::log10(rms), 20 * std::log10((double)pico));
}

int main() {
    const double sr = 48000;
    const int n = (int)(sr * 4);
    std::mt19937 rng(7);
    std::normal_distribution<float> ruido(0, 1);

    auto gerarVoz = [&]() {
        std::vector<float> v(n, 0);
        for (double ini : {0.2, 1.4, 2.6}) {
            double fase = 0;
            for (int i = (int)(ini * sr); i < (int)((ini + 1.0) * sr) && i < n; ++i) {
                double tt = i / sr - ini;
                double f0 = 140 + 25 * std::sin(2 * 3.14159265358979323846 * 2.2 * tt);
                fase += 2 * 3.14159265358979323846 * f0 / sr;
                double env = std::min(1.0, tt / 0.05) * std::min(1.0, (1.0 - tt) / 0.1);
                double s = 0;
                for (int k = 1; k <= 8; ++k) s += std::sin(k * fase) / k;
                float sib = (std::fmod(tt, 0.28) < 0.07) ? ruido(rng) * 0.18f : 0;
                v[i] = (float)(s * 0.22 * env) + sib * (float)env;
            }
        }
        return v;
    };

    auto voz = gerarVoz();
    medir("voz original", voz, voz);

    const char* descricoes[2] = {
        "voz colada no beat, gravezão, pouco reverb, tira a sibilância, punch",
        "voz espaçosa e longe, muito reverb, muito brilho, suave",
    };
    bool ok = true;
    for (int d = 0; d < 2; ++d) {
        auto r = ghost::interpretarDescricao(descricoes[d]);
        std::printf("\nDescrição %c: \"%s\"\n  entendido:", 'A' + d, descricoes[d]);
        for (auto& a : r.aplicadas) std::printf(" [%s]", a.c_str());
        std::printf("\n  knobs: colada=%.2f grave=%.2f brilho=%.2f reverb=%.2f sib=%.2f punch=%.2f\n",
                    r.params.colada, r.params.grave, r.params.brilho,
                    r.params.reverb, r.params.sibilancia, r.params.punch);

        std::vector<float> l = voz, rr = voz;
        ghost::GhostMix mix;
        mix.prepare(sr);
        mix.setParams(r.params);
        mix.process(l.data(), rr.data(), n);
        char nome[64];
        std::snprintf(nome, sizeof nome, "saída %c", 'A' + d);
        medir(nome, l, rr);
        for (float s : l) if (!std::isfinite(s) || std::abs(s) > 0.9f) ok = false;
    }

    // parser: graduação e autotune
    auto pouco = ghost::interpretarDescricao("pouco reverb");
    auto muito = ghost::interpretarDescricao("muito reverb");
    auto tune = ghost::interpretarDescricao("com autotune");
    std::printf("\npouco reverb=%.2f · muito reverb=%.2f · aviso autotune: %s\n",
                pouco.params.reverb, muito.params.reverb,
                tune.avisos.empty() ? "FALTOU" : tune.avisos[0].c_str());
    if (!(pouco.params.reverb < muito.params.reverb)) ok = false;
    if (tune.avisos.empty()) ok = false;

    std::printf("\n%s\n", ok ? "✅ TODOS OS TESTES PASSARAM" : "❌ FALHOU");
    return ok ? 0 : 1;
}
