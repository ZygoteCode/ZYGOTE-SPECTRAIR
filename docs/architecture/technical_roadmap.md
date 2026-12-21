# Roadmap tecnica (milestone e criteri di accettazione)

Stato al 2026-12-21, versione 0.2.0. Ogni milestone ha criteri verificabili; non si passa alla successiva con errori critici aperti.

| Milestone | Contenuto | Criteri di accettazione | Stato |
|---|---|---|---|
| **M0** Audit | repository, toolchain, dipendenze, vincoli | build pulita, licenze chiarite | **fatto** |
| **M1** Ricerca | concorrenti, letteratura, psicoacustica, lamentele, brevetti; per la v0.2 tecniche DSP (99 fonti) | documenti con fonti etichettate | **fatto** (`docs/research/`, `docs/decisions/patents.md`) |
| **M2** Fondamenta DSP | FFT, STFT/WOLA, scale ERB, parametri, kernel SIMD | ricostruzione < 2·10⁻⁵, latenza esatta, zero allocazioni, kernel uguali alla versione portabile | **fatto** (test) |
| **M3** Analisi | picchi, tonalità, presenza, persistenza a eventi, banda bassa, lungo periodo, note, formanti, mascheramento | selettività su armoniche, falsi positivi bassi su rumore e voce pulita | **fatto** (test, `VALIDATION_v0.2.md`) |
| **M4** Controllo risonanze | soglia, Depth, Detail, Selectivity, Max Cut con pendenza, bande, range, protezioni | ≥ 3 dB sulla risonanza, < 0,3 dB sulle altre armoniche, Max Cut mai superato, indipendenza dal livello | **fatto** (test) |
| **M5** Ricostruzione armonica | lift dinamico, generatore ADAA 4×, Timbre, Restore | aliasing udibile assente (ANMR < −10 dB), nessuna armonica dalla banda bassa, nessun intervento sulle registrazioni scure | **fatto**, salvo 14 kHz a 44,1 kHz con Excitation al massimo (−3 dB) |
| **M6** Coerenza temporale | smussatura frequenza/tempo, limiti di velocità | nessun bin isolato, invarianza a blocchi, kurtosis ≤ 0,2 ai default | **fatto** (≤ 0,04 ai default; fino a 0,39 in Ultra con impostazioni forti) |
| **M7** Coordinamento | ZSCI, ZSB | test A/B/C/D; budget che scala prima l'enhancement | **fatto** |
| **M8** Stereo e sidechain | L/R, M/S con bilanciamento, link adattivo, Key, Unmask | mono resta mono, sidechain efficace | **fatto** (test) |
| **M9** GUI | display modificabile, cronologia, pagine, browser, A/B e morphing, tastiera, colori per il daltonismo | snapshot, nessun lavoro nel thread audio | **fatto**; uso con lettori di schermo **da provare** |
| **M10** Preset | 271 in 36 categorie, tag, ritaratura oggettiva | validazione automatica di tutti i file | **fatto**; ascolti **da fare** |
| **M11** Validazione | sintetici, canto, parlato, confronto fra versioni | report riproducibili | **fatto** per misure; **ascolti, strumenti reali e confronti con altri prodotti da fare** |
| **M12** Ottimizzazione | CPU, memoria | CPU misurata per modo | **fatto**: circa metà della v0.1 |
| **M13** Compatibilità | DAW principali, pluginval | prove reali | **da fare** (serve il proprietario; pluginval è un download da approvare) |
| **M14** Release candidate | stabilità, installazione, recall | checklist | **da fare** |

## Prossimi passi tecnici (in ordine)
1. **Ascolti a loudness allineata** dei preset e delle impostazioni di default: tutto ciò che è tarato oggi lo è con le misure.
2. **Canto**: sulle note tenute la v0.2 è alla pari con la v0.1, non meglio; le formanti alte di un cantante stanno ferme e sono strette come una
   risonanza. Idee da provare: evidenza di lungo periodo per fonema invece che per frame; confronto fra brani diversi della stessa voce
   (ciò che resta in tutti è microfono o stanza, ciò che cambia con la vocale è voce). Sotto 700 Hz si prende poco su tutte le voci.
3. Profilo delle note: distinguere la nota su cui la melodia torna sempre da una risonanza (falso taglio fino a −1,7 dB a Depth 60 %), per
   esempio confrontando i livelli della stessa nota suonata con parziali diversi.
4. Zero Latency: finestra d'analisi più corta sopra 2 kHz per accorciare i 51 ms.
5. Tagli più stretti di tre bin nel basso nei modi STFT, con lo stesso banco di campane di Zero Latency.
6. Strumenti e mix reali con licenza esplicita nella validazione.
7. Prove in più DAW e con pluginval; firma dei binari; macOS.
8. Revisione brevettuale professionale prima di qualunque distribuzione commerciale.
