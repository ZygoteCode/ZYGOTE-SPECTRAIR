"""Writes Research/Reports/VALIDATION_v0.6.md from the raw outputs in Research/Reports/v0.6_raw/held.

The raw files are the printed output of the scripts named in each section: Restore with the renderer of v0.6.1, LEARN with that of
v0.6.0 (the same there) and, where the previous release is judged, with the renderer built from the tag v0.5.0 (SPECTRAIR_RENDER, SPECTRAIR_RENDER_OLD):

  v06_material.py held                                                  > held/material.txt
  v06_restore.py --set held --cuts 4 "v0.5:algorithm=5" "v0.6:algorithm=6" > held/restore_4.txt      (8 and 12 kHz the same)
  v06_balance.py --set held --cuts 4,8 v0.5=5 v0.6=6                    > held/balance.txt
  v06_balance.py --jumps                                                > jumps.txt
  v06_texture.py --set held --cut 4 "v0.5:algorithm=5" "v0.6:algorithm=6"  > held/texture_4.txt      (8 kHz the same)
  v06_codecs.py --set held                                              > held/codecs.txt
  v06_codecs.py --set held --alarms                                     > held/alarms.txt
  v06_evidence_fit.py exam --set held --levels                          > held/ear.txt
  v06_evidence_fit.py exam --set held --old --levels                    > held/ear_old.txt
  v06_bands.py --set held                                               > held/bands.txt
  v06_learn.py --set held --each 4                                      > held/learn.txt
  v06_learn.py --set held --each 4 --old                                > held/learn_old.txt
  v06_knobs.py --set held                                               > held/knobs.txt
  v06_learn.py --set dev --each 4 --worst                               > dev_learn_worst.txt

No number in the tables is typed by hand; the sentences around them are.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RAW = ROOT / "Research" / "Reports" / "v0.6_raw"
OUT = ROOT / "Research" / "Reports" / "VALIDATION_v0.6.md"
GROUP = {"read": "voci lette", "sung": "voci cantate", "guitar": "chitarre", "music": "canzoni", "all": "**tutto**"}


BODY = """# Validazione della v0.6 (31/12/2026)

Scritto da `Research/Experiments/v06_validation.py`: le tabelle vengono dai file in `v0.6_raw/`, che sono l'uscita degli script; le frasi sono a mano.
Confronti con la v0.5.0 (renderer costruito dal tag, o Algorithm v0.5, che è lo stesso motore campione per campione). Decibel di livello; 48 kHz.

**Restore è quello della v0.6.1.** La v0.6.0, uscita poche ore prima, aveva un difetto che il suo esame non poteva vedere perché guardava solo sopra il taglio (§3). La correzione è stata decisa su *fit* e *dev*, ma il
difetto era stato visto anche sull'esame, che quindi è stato guardato due volte. LEARN non è cambiato fra le due.

**Materiale.** Registrazioni con licenza libera, copie locali mai distribuite (autori in `THIRD_PARTY_NOTICES.md`), divise per persona:
*fit* (114 registrazioni: le costanti vengono da qui), *dev* (55: su queste si sono prese le decisioni), *esame* (81: guardate alla fine, a costanti ferme).
VCTK, TSP, URSing, GuitarSet e Free Music Archive sono nuove per il progetto; le persone d'esame di PTDB-TUG e VocalSet erano già state misurate nelle versioni
precedenti, mai per Restore né per questo LEARN. Due limiti della divisione: GuitarSet è diviso per brano (stesse chitarre e stessi sei musicisti in tutti gli insiemi), URSing per canzone (qualche cantante può ricorrere). Ogni registrazione dura dodici secondi.
**Se non è scritto altro, i numeri sono quelli dell'esame.** Nessun ascolto: dove si dice "più vicino", è una misura.

## In breve

- **Restore**, registrazioni tagliate a 8 kHz e restaurate, errore del livello sopra il taglio sui suoni intonati: voci lette 7,7 → 4,4 dB, cantate 9,7 → 5,2,
  chitarre 6,1 → 3,8, canzoni 5,8 → 4,3; su consonanti, respiri e attacchi 6,9 → 5,0, 6,1 → 3,7, 4,5 → 2,8, 5,2 → 4,2. Tagliate a 4 kHz migliora in sette casi su otto;
  non migliora sulle canzoni fuori dai suoni intonati (7,9 → 8,1 dB).
- **File veri**: la fine della banda si trova come nella v0.5 (telefono e MP3 a 32 e 24 kbit/s 18 volte su 18); l'errore sopra la fine scende in ogni caso (MP3 a 32 kbit/s 6,1 → 4,4 dB sui suoni
  intonati, telefono 11,5 → 9,1).
- **Ciò che resta sotto il taglio non viene coperto**: più di 6 dB di troppo in 0 registrazioni su 81, a 4 e a 8 kHz (v0.5: 2 e 7; v0.6.0: 5 e 0). Bilanciamento sopra il taglio, errore medio: 6,8 → 4,9 dB a 4 kHz,
  5,9 → 4,2 a 8 kHz; le canzoni però restano circa 3 dB più scure del vero.
- **LEARN**, imparato su una registrazione e giudicato su un'altra (32 casi), quota di coloritura tolta / danno sulla registrazione pulita: LIGHT 8 % / 0,21 dB →
  8 % / 0,08; NATURAL 9 % / 0,28 → 14 % / 0,17; FIRM 11 % / 0,37 → 21 % / 0,34. Le impostazioni di serie: 9 % / 0,21. Non migliora FIRM sul canto (13 → 9 %) e la sua
  banda peggiore (−1,51 → −2,32 dB).
- **Una banda sul punto giusto** toglie 4,2 dB di una risonanza di +10; le impostazioni di serie 0,7.
- **Sessioni vecchie intatte**: con Algorithm v0.5 e v0.4 i 33 casi di `v04_identity.py` danno gli stessi campioni della v0.5.0.
- **Il resto del motore non è cambiato**: con Restore spento Algorithm v0.6 dà gli stessi campioni di v0.5.

## 1. Che cosa non cambia

`v04_identity.py`, 33 casi mono e stereo (ogni qualità, M/S, link, sidechain Key e Unmask, profilo del brano, riferimento, monitor, limitatore, De-Ess, armoniche, tre
casi con Restore, 44,1/48/96 kHz) contro il renderer della v0.5.0: differenza massima 0 con Algorithm v0.5, 0 con Algorithm v0.4 e, spegnendo Restore da entrambe le parti, 0 anche con
Algorithm v0.6. In più, una sessione salvata dal VST3 della v0.5.0 (come sta, e con Restore acceso) aperta nel VST3 della v0.6.0 in un host: compare come Algorithm v0.5 e dà gli stessi campioni.

## 2. Restore: il livello degli acuti

Ogni registrazione è tagliata di netto (fase lineare), restaurata con Restore al 100 % e Auto, e confrontata con l'originale ogni 10 ms in ogni banda ERB sopra il taglio.
*Errore*: radice della media dei quadrati, dB. *Troppo forte*: quota di bande con più di 6 dB in eccesso. *Intonati* e *consonanti, respiri* vengono dall'originale (periodicità
sotto 1,2 kHz), non da ciò che guarda il plug-in. I livelli sono tenuti alla soglia d'udito in quiete: ciò che nessuno sente non conta, per questo a 12 kHz gli errori sono piccoli per tutti.

<!-- table restore held -->

Dove resta indietro: a 4 kHz un errore di 7-10 dB è ancora grande (l'ottava 4-8 kHz di una voce dipende dalla vocale e dalla persona più che da ciò che sta sotto); sulle voci cantate
un quarto delle bande è ancora troppo forte.

## 3. Restore: il bilanciamento, e ciò che sta sotto il taglio

Altro modo di guardare: livello medio (potenza) dell'intera registrazione, come lo mostra un analizzatore, dopo i primi tre secondi. *Sopra*: dal taglio a un'ottava più su (al massimo 16 kHz), meno l'originale: mediana e,
fra parentesi, dimensione media dell'errore. *Coperte*: registrazioni in cui appena sotto il taglio (fra 0,82 e 0,97) c'è più di 6 dB di troppo, cioè suono nuovo sopra ciò che c'era ancora. *Mancate*: fine mai trovata (escluse dal resto).

<!-- table balance held -->

**Il difetto della v0.6.0.** Sopra la formante del cantante (circa 3 kHz) molte voci cadono di 20-50 dB in mezzo chilohertz, come un filtro. La regola che cerca la fine vera di un file ricampionato la scambiava per quella: Restore partiva
fino a 750 Hz troppo in basso e copriva gli acuti deboli rimasti, da 9 a 29 dB di troppo fra 3,3 e 3,9 kHz, in 9 registrazioni cantate su 80 tagliate a 4 kHz (5 su 24 dell'esame). Due rimedi: sotto i 7 kHz si parte dove la
registrazione finisce davvero; e in media su tre secondi il suono nuovo non supera di oltre 8 dB ciò che c'è appena sotto la fine, come accade in tutte le registrazioni intere tranne circa una su cento (`jumps.txt`, 169
registrazioni). Risultato: 0 su 250 a 4 kHz (*fit*, *dev* ed esame insieme).

**Dove non è meglio.** Le canzoni escono in media 3 dB più scure del vero; la v0.5 in media era giusta, con errori più grandi nei due sensi. A 8 kHz l'errore medio delle chitarre
(2,0 → 2,4 dB) e delle voci lette (3,9 → 4,0) non scende. Le rette stimano il livello tipico in decibel, e i momenti forti (piatti, attacchi) restano sotto.
Provati e lasciati, su *dev*: dinamica della stima più ampia e margine della pendenza più piccolo; aggiustavano le canzoni e peggioravano le voci.

## 4. Restore: di che cosa sono fatti gli acuti

Quanto la banda generata si ripete al periodo dell'altezza, nella struttura fine (armoniche: verso 1; rumore: circa 0,1) / nell'inviluppo (rumore costante: 0; soffio che pulsa con la
voce: di più). Fotogrammi intonati delle voci.

<!-- table texture held -->

La v0.5 pulsava troppo (0,59-0,69 contro 0,31-0,55 del vero): si sentirebbe come un ronzio. La v0.6 sta vicina al vero nell'inviluppo; nella struttura fine resta sotto sulle note cantate fra 6 e 12 kHz:
lì il vero ha armoniche più nitide.

## 5. Restore: file veri

Diciotto registrazioni passate per i codificatori di ffmpeg o per una linea telefonica simulata (300-3400 Hz, 8 kHz, μ-law) e riportate a 48 kHz; Restore in Auto.

<!-- table codecs held -->

AAC e Opus riempiono da soli i loro acuti: una fine si trova solo sopra i 18 kHz (3 file AAC su 18). **Falsi allarmi**: 7 registrazioni intatte su 81, le stesse con v0.5 e v0.6, tutte canzoni MP3. Quattro finiscono davvero fra 18,5 e 19,25 kHz; in tre la banda finisce a
16-17,5 kHz per quattro-sei secondi (`alarms_detail.txt`), probabilmente perché lì il codificatore ha lasciato cadere gli acuti. Nessuna voce e nessuna chitarra.

## 6. LEARN: l'orecchio

A ogni registrazione viene aggiunta una risonanza (Q da 4 a 14, 250 Hz-9 kHz) e si chiede in ogni punto se è aggiunta o della sorgente. *Area ROC*: 1 = distingue sempre, 0,5 = tira a
sorte. Il giudizio della v0.5 era il profilo medio nel tempo degli stessi secondi.

<!-- table ear held -->

La v0.5 prendeva per risonanze da 3 a 7 gobbe naturali di ogni registrazione pulita: su un cantante, quasi 7. La v0.6 ne segna meno di una, ma è prudente: da *possible* (40 %) in su
trova circa due risonanze forti su tre sulle voci e nelle canzoni, da *likely* (60 %) in su al massimo una su quattro. Sulle chitarre trova poco: in dodici secondi sente quattro suoni diversi, e quattro sono
pochi (nel plug-in LEARN ascolta fino a venti secondi). Sulle canzoni l'area migliora solo a +4 dB; i posti sbagliati scendono anche lì.

## 7. LEARN: che cosa fa una banda sul punto giusto

Diciassette voci, risonanza di +10 dB (Q 12) a 700, 1500, 3000 e 6000 Hz; cambiamento di livello (`v06_bands.py`).

<!-- table bands held -->

Oltre +8 dB di Sensitivity non si guadagna altro: LEARN usa da +4 a +12 dB e Depth da 100 a 200 %, secondo la certezza. Se la banda è messa per errore su una voce pulita, lì toglie circa 1 dB.

## 8. LEARN: dal primo all'ultimo passo

LEARN ascolta una registrazione, con o senza due risonanze aggiunte (da +5 a +10 dB, Q da 4 a 12, 300 Hz-8 kHz); le impostazioni che propone lavorano su **un'altra** registrazione della stessa voce, chitarra o
canzone, passata per la stessa catena. *Tolto*: quota della coloritura aggiunta che scompare. *Danno*: quanto cambia la registrazione pulita, media delle bande ERB (fra parentesi la banda peggiore).
De-Ess, aria e Restore esclusi.

<!-- table learn held -->

Con la v0.5 premere LEARN valeva quanto non premerlo: NATURAL toglieva quanto le impostazioni di serie e danneggiava di più. Con la v0.6 LIGHT toglie quanto le impostazioni di serie con meno di metà del danno,
NATURAL una volta e mezza con meno danno, FIRM più del doppio con più danno (ed è spesso una banda sola, profonda: la sua banda peggiore peggiora). Dove non migliora: FIRM sul canto; LIGHT e NATURAL sulle canzoni
tolgono un po' meno della v0.5, con meno di metà del danno; LIGHT anche sulle chitarre (14 → 11 %). Restano numeri piccoli: otto registrazioni per riga, e anche con FIRM quattro quinti della coloritura restano dove sono.
**I casi peggiori** (*dev*, 32 casi, `dev_learn_worst.txt`), perché una media li nasconde: più coloritura di prima in 0 casi su 16 con LIGHT, 2 con NATURAL e 3 con FIRM (al massimo × 1,12; le impostazioni di serie 1
su 16, × 1,08); la banda toccata più a fondo su una registrazione pulita è −3,5 / −3,2 / −3,7 dB (di serie −3,6).
Fra le 32 registrazioni colorate LEARN ha trovato (certezza oltre il 40 %) il 56 % delle risonanze; su quelle pulite ha segnato 0,38 posti ciascuna.

## 9. LEARN: le altre manopole

Otto registrazioni per tipo, come sono e con un difetto noto (`v06_knobs.py`, `held/knobs.txt`).

- **Restore**: proposto per tutte le voci e le chitarre tagliate a 8 kHz e per 7 canzoni su 8; mai per voci e chitarre intere; per una canzone com'è, un MP3 che in quel passaggio finisce a 16 kHz.
- **De-Ess**: su nessuna voce com'è. Con le consonanti alzate di 8 dB, su 7 lettori su 8 (in media 56 %) e su un cantante su 8 (nel canto le consonanti sono poche e deboli). Sbaglia su una canzone,
  un brano elettronico molto brillante: prende i piatti per «s». Il testo del plug-in per questo dice "s sounds or cymbals".
- **Aria**: su 6 chitarre su 8 (sono registrazioni scure) e su una canzone, su nessuna voce; mai quando gli acuti sono fruscio (0 su 32) o ha trovato la fine della registrazione; la propone invece sull'unica
  canzone tagliata a 8 kHz di cui non ha trovato la fine.
- Il limite di 17 kHz per Restore è stato messo dopo l'esame (tre canzoni di sviluppo su 47 lo ricevevano a 18-19 kHz). L'esame è stato ripetuto: nessuna di queste cifre è cambiata.

## 10. Che cosa non è verificato

- Nessun ascolto, né di Restore né di LEARN. Un errore più piccolo non vuol dire per forza un suono più bello.
- La CPU non è stata misurata (decisione del proprietario). Con Restore spento il motore è quello della v0.5.
- Nessuna prova in DAW reali.
- Le voci lette sono tutte in inglese; l'unico strumento da solo è la chitarra acustica.
"""


def it(x: str | float, places: int | None = None) -> str:
    """Italian number: comma, true minus."""
    s = f"{float(x):.{places}f}" if places is not None else str(x).strip()
    return s.replace("+", "").replace("-", "−").replace(".", ",")


def raw(which: str, name: str) -> list[str]:
    return (RAW / which / name).read_text(encoding="utf-8", errors="replace").splitlines()


def restore(which: str) -> list[str]:
    out = ["| Taglio | Materiale | Suoni | Senza Restore | v0.5: errore / troppo forte | v0.6: errore / troppo forte |", "|---|---|---|---|---|---|"]
    for cut in (4, 8, 12):
        for line in raw(which, f"restore_{cut}.txt"):
            m = re.match(r"\s*\d+ k\s+(\w+)\s+(voiced|unvoiced)\s+(.*)", line)
            if not m:
                continue
            cells = re.findall(r"([+-]?[\d.]+)\s*/\s*([\d.]+)\s*/\s*(\d+)", m[3])
            kind = {"voiced": "intonati", "unvoiced": "consonanti, respiri"}[m[2]] if m[1] in ("read", "sung") else {"voiced": "intonati", "unvoiced": "altri"}[m[2]]
            out.append(f"| {cut} kHz | {GROUP[m[1]]} | {kind} | {it(cells[0][1])} | {it(cells[1][1])} / {cells[1][2]} % | {it(cells[2][1])} / {cells[2][2]} % |")
    return out


def balance(which: str) -> list[str]:
    out = ["| Taglio | Materiale | Sopra, v0.5 | Sopra, v0.6 | Coperte, v0.5 → v0.6 | Mancate, v0.5 → v0.6 |", "|---|---|---|---|---|---|"]
    rows = {}
    for line in raw(which, "balance.txt"):
        m = re.match(r"\s*(\d+) k\s+(\w+)\s+(v0\.[56])\s+above\s+(\S+)\s+\(.*?\)\s+(\S+)\s+below\s+(\S+)\s+(\S+), buried\s+(\d+)\s+missed (\d+) of (\d+)", line)
        if m:
            rows[m[1], m[2], m[3]] = m.groups()[3:]
    for cut in ("4", "8"):
        for g in ("read", "sung", "guitar", "music", "all"):
            a, b = rows[cut, g, "v0.5"], rows[cut, g, "v0.6"]
            out.append(f"| {cut} kHz | {GROUP[g]} | {it(a[0])} ({it(a[1])}) dB | {it(b[0])} ({it(b[1])}) dB | {a[4]} → {b[4]} su {a[6]} | {a[5]} → {b[5]} |")
    return out


def texture(which: str) -> list[str]:
    out = ["| Taglio | Voci | Registrazione | 4,2-6 kHz | 6-8 kHz | 8,3-12 kHz | 12-16 kHz |", "|---|---|---|---|---|---|---|"]
    names = {"original": "intera (il vero)", "steady noise": "rumore costante", "v0.5": "v0.5", "v0.6": "v0.6"}
    for cut in (4, 8):
        for line in raw(which, f"texture_{cut}.txt"):
            m = re.match(r"(original|steady noise|v0\.5|v0\.6)\s+(read|sung)\s+(.*)", line)
            if not m or m[1] == "steady noise":
                continue
            cells = [f"{it(a)} / {it(b)}" if a != "nan" else "" for a, b in re.findall(r"(nan|[\d.]+)\s*/\s*(nan|[\d.]+)", m[3])]
            out.append(f"| {cut} kHz | {'lette' if m[2] == 'read' else 'cantate'} | {names[m[1]]} | " + " | ".join(cells) + " |")
    return out


def codecs(which: str) -> list[str]:
    out = ["| File | Fine trovata, v0.5 → v0.6 | dopo (v0.6) | Errore sopra la fine, intonati / altri: v0.5 | v0.6 |", "|---|---|---|---|---|"]
    for line in raw(which, "codecs.txt")[1:]:
        m = re.match(r"(.{14})\s*v0\.5:\s*(\d+/\d+) at\s+\S+ \(\s*\d+\),\s+(\S+) s \|\s+(\S+) /\s+(\S+)\s+v0\.6:\s*(\d+/\d+) at\s+\S+ \(\s*\d+\),\s+(\S+) s \|\s+(\S+) /\s+(\S+)", line)
        if not m:
            continue
        dash = lambda a, b: "nessuno da misurare" if a == "nan" else f"{it(a)} / {it(b)} dB"
        name = {"16 kHz file": "file a 16 kHz", "telephone": "telefono"}.get(m[1].strip(), m[1].strip().replace("k", " kbit/s"))
        out.append(f"| {name} | {m[2]} → {m[6]} | {it(m[7]) + ' s' if m[7] != 'nan' else '-'} | {dash(m[4], m[5])} | {dash(m[8], m[9])} |")
    return out


def ear(which: str) -> list[str]:
    rows = {}
    for name in ("ear.txt", "ear_old.txt"):
        for line in raw(which, name):
            m = re.match(r"\s*(read|sung|guitar|music)\s+belief > ([\d.]+): found\s+(\d+)/\s*(\d+)/\s*(\d+) %, wrong ([\d.]+)", line)
            if m:
                rows[name, m[1], "at " + m[2]] = m.groups()[2:]
                continue
            m = re.match(r"(read|sung|guitar|music)\s+([\d.]+/[\d.]+/[\d.]+)\s+\S+\s+[\d.]+\s+[\d.]+\s+([\d.]+)", line)
            if m:
                rows[name, m[1], "area"], rows[name, m[1], "wrong"] = m[2].split("/"), m[3]
    out = ["| Materiale | Area ROC a +4 / +7 / +10 dB: v0.5 | v0.6 | v0.6: trovate a +10 dB, certezza oltre 40 % / 60 % | v0.6: posti sbagliati per registrazione pulita, oltre 40 % / 60 % | v0.5: posti sbagliati |", "|---|---|---|---|---|---|"]
    for g in ("read", "sung", "guitar", "music"):
        a, b = rows["ear.txt", g, "at 0.4"], rows["ear.txt", g, "at 0.6"]
        out.append(f"| {GROUP[g]} | {' / '.join(map(it, rows['ear_old.txt', g, 'area']))} | {' / '.join(map(it, rows['ear.txt', g, 'area']))} | {a[2]} / {b[2]} % | {it(a[3])} / {it(b[3])} | {it(rows['ear_old.txt', g, 'wrong'])} |")
    return out


def bands(which: str) -> list[str]:
    names = {"default settings": "impostazioni di serie", "Depth 100 %, Deep Range": "Depth 100 % e Deep Range", "band, Sensitivity 0 dB, Depth 200 %": "banda sul punto, Sensitivity 0 dB, Depth 200 %",
             "band, Sensitivity +8 dB, Depth 200 %": "banda sul punto, Sensitivity +8 dB, Depth 200 %", "band, Sensitivity +12 dB, Depth 200 %": "banda sul punto, Sensitivity +12 dB, Depth 200 %"}
    out = ["| Impostazione | Sulla risonanza (700 / 1500 / 3000 / 6000 Hz) | Stesso punto, voce pulita | Taglio più profondo altrove |", "|---|---|---|---|"]
    for line in raw(which, "bands.txt"):
        for n, text in names.items():
            if line.startswith(n.ljust(40)):
                v = line[40:].split()
                out.append(f"| {text} | {it(v[0])} dB ({' / '.join(it(a) for a in v[1].split('/'))}) | {it(v[2])} dB | {it(v[3])} dB |")
    return out


def learn(which: str) -> list[str]:
    names = {"none": "niente", "default": "impostazioni di serie", "light": "LIGHT", "natural": "NATURAL", "firm": "FIRM"}
    rows = {}
    for name in ("learn.txt", "learn_old.txt"):
        for line in raw(which, name):
            m = re.match(r"(read|sung|guitar|music|all)\s+(none|default|light|natural|firm)\s+([\d.]+)\s+(-?\d+)%\s+([\d.]+)\s+(-?[\d.]+)\s+(\d+/\d+)", line)
            if m:
                rows[name, m[1], m[2]] = m.groups()[2:]
    out = ["| Materiale | Impostazioni | v0.5: tolto / danno (banda peggiore) | v0.6: tolto / danno (banda peggiore) |", "|---|---|---|---|"]
    for g in ("read", "sung", "guitar", "music", "all"):
        for k in ("default", "light", "natural", "firm"):
            if ("learn.txt", g, k) not in rows:
                continue
            cell = lambda r: f"{it(r[1])} % / {it(r[2])} dB ({it(r[3])})" + ("" if r[4].split("/")[0] == r[4].split("/")[1] else f", proposta {r[4]} volte")
            a, b = rows["learn_old.txt", g, k], rows["learn.txt", g, k]
            out.append(f"| {GROUP[g]} | {names[k]} | {cell(a) if k != 'default' else cell(b)} | {cell(b)} |")
    return out


def last(which: str, name: str, start: str) -> str:
    return next((line for line in raw(which, name) if line.startswith(start)), "")


def main() -> None:
    body = BODY
    for tag, make in {"restore": restore, "balance": balance, "texture": texture, "codecs": codecs, "ear": ear, "bands": bands, "learn": learn}.items():
        body = body.replace(f"<!-- table {tag} held -->", "\n".join(make("held")))
    OUT.write_text(body, encoding="utf-8")
    print("written:", OUT)


if __name__ == "__main__":
    main()
