# Roadmap tecnica (milestone e criteri di accettazione)

Stato al 2026-12-22, versione 0.5.0. Ogni milestone ha criteri verificabili; non si passa alla successiva con errori critici aperti.

| Milestone | Contenuto | Criteri di accettazione | Stato |
|---|---|---|---|
| **M0** Audit | repository, toolchain, dipendenze, vincoli | build pulita, licenze chiarite | **fatto** |
| **M1** Ricerca | concorrenti, letteratura, psicoacustica, lamentele, brevetti; per la v0.2 tecniche DSP (99 fonti) | documenti con fonti etichettate | **fatto** (`docs/research/`, `docs/decisions/patents.md`) |
| **M2** Fondamenta DSP | FFT, STFT/WOLA, scale ERB, parametri, kernel SIMD | ricostruzione < 2·10⁻⁵, latenza esatta, zero allocazioni, kernel uguali alla versione portabile | **fatto** (test) |
| **M3** Analisi | picchi, tonalità, presenza, persistenza a eventi, banda bassa, lungo periodo, note, formanti, mascheramento | selettività su armoniche, falsi positivi bassi su rumore e voce pulita | **fatto** (test, `VALIDATION_v0.2.md`) |
| **M4** Controllo risonanze | soglia, Depth, Detail, Selectivity, Max Cut con pendenza, bande, range, protezioni | ≥ 3 dB sulla risonanza, < 0,3 dB sulle altre armoniche, Max Cut mai superato, indipendenza dal livello | **fatto** (test) |
| **M5** Ricostruzione armonica | lift dinamico, generatore ADAA 4×, Timbre, Restore | aliasing udibile assente (ANMR < −10 dB), nessuna armonica dalla banda bassa, nessun intervento sulle registrazioni scure | **fatto** (v0.4: a 14 kHz, 44,1 kHz, Excitation al massimo −66 dB) |
| **M6** Coerenza temporale | smussatura frequenza/tempo, limiti di velocità | nessun bin isolato, invarianza a blocchi, kurtosis ≤ 0,2 ai default | **fatto** (≤ 0,04 ai default; fino a 0,39 in Ultra con impostazioni forti) |
| **M7** Coordinamento | ZSCI, ZSB | test A/B/C/D; budget che scala prima l'enhancement | **fatto** |
| **M8** Stereo e sidechain | L/R, M/S con bilanciamento, link adattivo, Key, Unmask | mono resta mono, sidechain efficace | **fatto** (test) |
| **M9** GUI | display modificabile, cronologia, pagine, browser, A/B e morphing, tastiera, colori per il daltonismo | snapshot, nessun lavoro nel thread audio | **fatto**; uso con lettori di schermo **da provare** |
| **M10** Preset | 271 in 36 categorie, tag, ritaratura oggettiva | validazione automatica di tutti i file | **fatto**; ascolti **da fare** |
| **M11** Validazione | sintetici, canto, parlato, confronto fra versioni, confronto con altri prodotti | report riproducibili | **fatto** per misure, confronto tecnico con otto prodotti (`COMPETITORS_v0.5.md`); **ascolti e strumenti reali da fare** |
| **M12** Ottimizzazione | CPU, memoria | CPU misurata per modo | **fatto**: circa metà della v0.1 |
| **M13** Compatibilità | DAW principali, pluginval | prove reali | **da fare** (serve il proprietario; pluginval è un download da approvare) |
| **M14** Release candidate | stabilità, installazione, recall | checklist | **da fare** |

## Prossimi passi tecnici (in ordine)
1. **Canto con note tenute**: la v0.5 (conferma dal rumore) riduce il danno sul cantato dritto da −2,65 a −2,42 dB sulle voci tenute da
   parte, ma a pari presa resta dietro Stabilizer, soothe2 e smart:EQ 4 (`COMPETITORS_v0.5.md`). Prima cosa da chiarire: quanta parte
   del taglio a 7-11 kHz è davvero sbagliata (servono cantanti ripresi con microfoni diversi e noti, o un ascolto). Servono anche voci
   mai viste: quelle tenute da parte sono ormai note. **Proposta studiata il 26/12/2026, non iniziata**: contare i suoni *diversi* in cui un
   picco ritorna invece dei secondi che dura (senza reti), poi una rete che impara come suona una voce e riconosce ciò che non le
   appartiene; la stessa rete come giudice di LEARN, per l'aria e per Restore. Studio in
   [Intelligenza artificiale in SPECTRAIR](<../research/reports/Intelligenza artificiale in SPECTRAIR.md>), formule e piano in
   [neural_design.md](../mathematics/neural_design.md). Primo passo: una misura di pochi minuti, senza reti, che dice se può funzionare.
   Nessun addestramento senza l'ordine del proprietario.
2. **Ascolti a loudness allineata** con la pagina di `v04_listening.py` (MUSHRA) e dei preset: tutto ciò che è tarato oggi lo è con le misure.
   Per scegliere fra due motori c'è un protocollo di mezz'ora in
   [orecchio_e_giudici.md](<../research/research_notes/Intelligenza artificiale in SPECTRAIR/orecchio_e_giudici.md>), § 7.
3. Fatto nella v0.5: riduzione più profonda con Deep Range (ancora sotto Stabilizer e Pro-Q 4); De-Ess più a fondo e più fermo sotto
   4 kHz (Pro-DS va ancora più a fondo); aria doppia senza toccare 2-5 kHz; smart:EQ 4 misurato (apprendimento in tempo reale nel banco);
   etichette vocale/sibilante indipendenti dal rivelatore.
4. Sotto 700 Hz si prende poco su tutte le voci.
5. Fatto nella v0.4: Low Latency con i filtri dello Zero Latency, Surgical Bass (opzione), De-Ess sul proprio percorso, exciter senza
   ripiegamento, surround fino al 9.1.6, istanze che si parlano, Tonal Focus, rilevatore addestrato.
6. Strumenti e mix reali con licenza esplicita nella validazione; versioni più recenti di soothe2 e spiff e smart:EQ 4 nel confronto.
7. Prove in più DAW (anche con il surround e le istanze collegate) e con pluginval; firma dei binari; macOS.
8. Revisione brevettuale professionale prima di qualunque distribuzione commerciale.
