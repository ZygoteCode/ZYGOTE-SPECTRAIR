# Decisione: licenze e dipendenze

- **Licenza del progetto**: GNU AGPL-3.0-only, come gli altri progetti ZYGOTE. JUCE 9 è disponibile sotto AGPLv3
  oppure con licenza commerciale; il progetto usa l'opzione AGPLv3, quindi il codice sorgente completo deve restare
  pubblico (repository GitHub pubblico, sorgente corrispondente a ogni release).
- **Dipendenze distribuite nel plug-in**: solo JUCE 9.0.7 (con i componenti che JUCE stesso include, elencati in
  `THIRD_PARTY_NOTICES.md`).
- **Dipendenze di sviluppo**: Catch2 3.16.1 (BSL-1.0) per i test; Python con NumPy/SciPy/Matplotlib (BSD/PSF) per
  l'analisi. Non sono distribuite.
- **FFT**: implementazione propria (`Source/DSP/Core/Fft.*`, radix-2 con fattorizzazione reale a metà lunghezza)
  per non legare la libreria DSP a JUCE né aggiungere una dipendenza; verificata contro una DFT diretta nei test.
  Se le misure di CPU lo richiederanno, si valuterà una libreria con licenza compatibile (BSD/MIT), documentando la
  scelta qui.
- **Materiale audio**: nessun file audio protetto viene distribuito. Corpus di prova sintetici generati dal codice;
  eventuali registrazioni reali solo con licenza compatibile, tenute fuori dal repository se la licenza non ne
  permette la redistribuzione.
