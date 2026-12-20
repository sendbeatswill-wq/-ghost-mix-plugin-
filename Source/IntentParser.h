// IntentParser.h — o "cérebro" estilo Playhead: descrição em português
// vira posição dos knobs. Mesma lógica do CLI ghost_mix.py, em C++ puro.
#pragma once
#include <cctype>
#include <cstddef>
#include <string>
#include <vector>
#include "GhostDSP.h"

namespace ghost {

// minúsculas + remove acentos (UTF-8 Latin-1) pra casar palavra-chave
inline std::string normalizar(const std::string& entrada) {
    std::string out;
    for (size_t i = 0; i < entrada.size();) {
        unsigned char c = entrada[i];
        if (c < 0x80) {
            out += (char)std::tolower(c);
            ++i;
        } else if (c == 0xC3 && i + 1 < entrada.size()) {
            unsigned char d = entrada[i + 1];
            char base = '?';
            if ((d >= 0xA0 && d <= 0xA5) || (d >= 0x80 && d <= 0x85)) base = 'a';
            else if (d == 0xA7 || d == 0x87) base = 'c';
            else if ((d >= 0xA8 && d <= 0xAB) || (d >= 0x88 && d <= 0x8B)) base = 'e';
            else if ((d >= 0xAC && d <= 0xAF) || (d >= 0x8C && d <= 0x8F)) base = 'i';
            else if (d == 0xB1 || d == 0x91) base = 'n';
            else if ((d >= 0xB2 && d <= 0xB6) || (d >= 0x92 && d <= 0x96)) base = 'o';
            else if ((d >= 0xB9 && d <= 0xBC) || (d >= 0x99 && d <= 0x9C)) base = 'u';
            out += base;
            i += 2;
        } else {
            ++i; // ignora outros bytes multibyte
        }
    }
    return out;
}

struct ResultadoDescricao {
    Params params;
    std::vector<std::string> aplicadas; // o que foi entendido, em português
    std::vector<std::string> avisos;
};

// força do modificador na mesma parte da frase: pouco=0.5, normal=1, muito=1.5
inline float forcaPerto(const std::string& t, size_t pos) {
    size_t inicio = t.rfind(',', pos);
    inicio = (inicio == std::string::npos) ? 0 : inicio + 1;
    if (pos - inicio > 22) inicio = pos - 22;
    std::string janela = t.substr(inicio, pos - inicio);
    if (janela.find("pouco") != std::string::npos ||
        janela.find("leve") != std::string::npos) return 0.5f;
    if (janela.find("muito") != std::string::npos ||
        janela.find("bastante") != std::string::npos ||
        janela.find("bem ") != std::string::npos) return 1.5f;
    return 1.0f;
}

inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

inline ResultadoDescricao interpretarDescricao(const std::string& descricao,
                                               Params base = Params{}) {
    std::string t = normalizar(descricao);
    ResultadoDescricao r;
    r.params = base;
    auto acha = [&](const char* palavra) { return t.find(palavra); };
    auto tem = [&](const char* palavra) { return acha(palavra) != std::string::npos; };

    if (tem("colada") || tem("colado") || tem("grudada")) {
        r.params.colada = 0.75f;
        r.aplicadas.push_back("voz colada no beat");
    }
    if (tem("na cara") || tem("por cima") || tem("na frente") || tem("dominando")) {
        r.params.colada = 1.0f;
        r.params.brilho = clamp01(r.params.brilho + 0.25f);
        r.aplicadas.push_back("voz na cara, por cima do beat");
    }
    if (auto pos = acha("grave"); pos != std::string::npos || tem("peso") || tem("encorpada")) {
        float f = (pos != std::string::npos) ? forcaPerto(t, pos) : 1.0f;
        r.params.grave = clamp01(0.65f * f + 0.15f);
        r.aplicadas.push_back("gravezão/peso");
    }
    if (auto pos = acha("brilho"); pos != std::string::npos || tem("presenca") || tem("clara")) {
        float f = (pos != std::string::npos) ? forcaPerto(t, pos) : 1.0f;
        r.params.brilho = clamp01(0.6f * f + 0.15f);
        r.aplicadas.push_back("brilho/presença");
    }
    if (tem("sibilancia") || tem("espeta") || tem("chiado")) {
        r.params.sibilancia = 0.85f;
        r.aplicadas.push_back("de-esser forte (tira a sibilância)");
    }
    if (tem("punch") || tem("impacto") || tem("porrada")) {
        r.params.punch = 0.8f;
        r.aplicadas.push_back("punch/impacto");
    }
    if (tem("seco") || tem("seca") || tem("sem reverb")) {
        r.params.seco = true;
        r.params.reverb = 0.0f;
        r.aplicadas.push_back("seco, sem reverb");
    } else if (auto pos = acha("reverb"); pos != std::string::npos) {
        float f = forcaPerto(t, pos);
        r.params.seco = false;
        r.params.reverb = clamp01(0.45f * f);
        r.aplicadas.push_back(f < 1 ? "pouco reverb" : (f > 1 ? "muito reverb" : "reverb moderado"));
        if (tem("espacosa") || tem("catedral")) {
            r.params.reverb = clamp01(r.params.reverb + 0.2f);
            r.aplicadas.push_back("espaçosa, ambiente grande");
        }
    } else if (tem("espacosa") || tem("catedral") || tem("ambiente grande")) {
        r.params.seco = false;
        r.params.reverb = 0.85f;
        r.aplicadas.push_back("espaçosa, ambiente grande");
    }
    if (tem("longe") || tem("distante")) {
        r.params.colada = clamp01(r.params.colada - 0.3f);
        if (!r.params.seco) r.params.reverb = clamp01(r.params.reverb + 0.25f);
        r.aplicadas.push_back("voz mais longe");
    }
    if (tem("suave") || tem("macia")) {
        r.params.brilho = clamp01(r.params.brilho - 0.25f);
        r.params.sibilancia = clamp01(r.params.sibilancia + 0.2f);
        r.aplicadas.push_back("suave/macia");
    }
    if (tem("autotune") || tem("afina")) {
        r.avisos.push_back("autotune não faço — afina no FL antes (Newtone/Auto-Tune)");
    }
    if (r.aplicadas.empty())
        r.avisos.push_back("não reconheci a descrição; tenta: colada, gravezão, pouco reverb, sibilância, punch...");
    return r;
}

} // namespace ghost
