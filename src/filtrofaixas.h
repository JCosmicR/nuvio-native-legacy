#ifndef NV_FILTROFAIXAS_H
#define NV_FILTROFAIXAS_H

#include "video.h"
#include "audioescolha.h"
#include "linguas.h"
#include "addons.h"
#include <string.h>
#include <strings.h>

// Nomes de faixa e de arquivo usam espacos, pontos, colchetes etc. Procurar
// palavras inteiras para que "Adventure", "AAC" e "Chinese" nao virem marcas.
static inline int filtro_marca(const char *s, int audio, const char *idioma) {
  static const char sep[] = " \t\r\n.[](){}_-+,:;/|";
  static const char *const ad[] = {
    "ad", "audiodescription", "audiodescrição", "audiodescricao", "audiodescripción",
    "audiodescripcion", "audiodescrizione", "hörfilm", "audio description",
    "audio-description", "audio described", "audio descriptive", "descriptive audio",
    "visually impaired", "visual impaired"
  };
  static const char *const sdh[] = {
    "sdh", "cc", "sme", "hearing impaired", "hearing-impaired", "hearingimpaired",
    "hearing.impaired", "hearing_impaired", "closed.captions", "closed_captions",
    "closed caption", "closed captions", "closed-captioned", "malentendants",
    "sourds", "surdo", "surdos", "deaf"
  };
  const char *const *marcas = audio ? ad : sdh;
  size_t n = audio ? sizeof ad / sizeof *ad : sizeof sdh / sizeof *sdh;
  if (!s || !*s) return 0;
  int hindi = idioma && (!strcasecmp(idioma, "hi") || !strcasecmp(idioma, "hin"));
  int negado = 0;
  for (s += strspn(s, sep); *s; s += strspn(s, sep)) {
    size_t tam = strcspn(s, sep);
    // "hi" tambem e o codigo ISO do hindi (inclusive no sufixo .hi.srt).
    if (!negado && !audio && !hindi && tam == 2 && !strncmp(s, "HI", 2) &&
        strncasecmp(s, "hi-fi", 5)) return 1;
    if (!negado) {
      for (size_t i = 0; i < n; i++) {
        const char *m = marcas[i];
        if (strncasecmp(s, m, 1)) continue;
        size_t k = strlen(m);
        if (!strncasecmp(s, m, k) && strchr(sep, s[k])) return 1;
      }
    }
    // "non-SDH", "no CC", "sans AD" indicam a faixa comum.
    negado = (tam == 2 && !strncasecmp(s, "no", 2)) ||
             (tam == 3 && (!strncasecmp(s, "non", 3) || !strncasecmp(s, "sem", 3))) ||
             (tam == 4 && !strncasecmp(s, "sans", 4));
    s += tam;
  }
  return 0;
}

static inline int filtro_ad(const VideoFaixa *f) {
  return f && (f->descricao || filtro_marca(f->nome, 1, NULL) || filtro_marca(f->rotulo, 1, NULL));
}

static inline int filtro_sdh(const VideoFaixa *f) {
  if (!f) return 0;
  if (f->sdh) return 1;
  // O classificador de rotulos tambem chama "non-SDH" de SDH. Quando
  // temos o nome original, interpretar a marca antes do rotulo gerado.
  if (f->nome[0]) return filtro_marca(f->nome, 0, f->idioma);
  return f->tipoLeg == LING_LEG_SDH || filtro_marca(f->rotulo, 0, f->idioma);
}

static inline int filtro_addon(const Legenda *l) {
  return l && (l->sdh || filtro_marca(l->arquivo, 0, l->idioma) || filtro_marca(l->rotulo, 0, l->idioma));
}

// Nunca renumerar: a memoria, o player e o conversor usam os indices originais.
// Se o player abriu em AD e nao ha preferencia, sair dela quando for possivel.
static inline int filtro_escolher_audio(AudioCand *c, const VideoFaixa *faixas, int n,
                                       int atual, int ocultar, int *origem) {
  int alternativa = -1;
  if (ocultar) {
    for (int i = 0; i < n; i++) {
      if (filtro_ad(&faixas[i])) c[i].pode = 0;
      if (c[i].pode && (alternativa < 0 || (c[alternativa].dts && !c[i].dts))) alternativa = i;
    }
  }
  int k = audioesc_escolher(c, n, origem);
  if (k < 0 && ocultar && atual >= 0 && atual < n && filtro_ad(&faixas[atual])) return alternativa;
  return k;
}
#endif
