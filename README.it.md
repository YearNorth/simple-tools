# SimpleTools per OBS Studio

[English](README.md)

Strumenti semplici per impaginare bene in OBS Studio: un filtro solo, **Stile**, per angoli arrotondati, bordo, ombra, bagliore e sfocatura, e un pannello piccolo che allinea, distribuisce e dispone gli elementi di una scena, ne copia lo stile e la trasformazione e disegna righelli, griglia e guide nella preview.

- **Filtro Stile**: sfocatura, angoli arrotondati (un raggio per tutti o uno per angolo), bordo (esterno, centrato o interno), ombra (colore, distanza, angolo, morbidezza, estensione), bagliore esterno e bagliore interno. Un filtro solo per tutto, calcolato sulla GPU. Per sorgenti e scene.
- **Il contenuto resta dov'è.** Bordo, ombra e bagliore hanno bisogno di spazio fuori dalla sorgente: il filtro allarga la sorgente di quello spazio e sposta indietro i suoi elementi nelle scene della stessa misura, così il contenuto non si muove. Se disattivi o togli il filtro, tutto torna com'era.
- **Pannello SimpleTools**: quattro pulsanti, **Allinea**, **Disponi**, **Copia e incolla** e **Guide**. Ognuno apre la pagina della sua categoria dentro il pannello, che resta aperta mentre lavori finché non torni indietro con la ×.
- **Allinea**: al canvas, alla selezione o al canvas meno un margine; a sinistra, al centro, a destra, in alto, in mezzo, in basso.
- **Disponi**: distribuisci in orizzontale o in verticale, stessa larghezza e stessa altezza, ritaglia a proporzione (16:9, 4:3, 1:1, 4:5, 9:16), e le disposizioni griglia, in riga, in colonna, principale e colonna, colonna e principale. Gli elementi si ingrandiscono o si riducono senza deformarsi.
- **Copia e incolla**: lo stile di un elemento, oppure la sua trasformazione (posizione, dimensione, rotazione, ritaglio), su altri elementi.
- **Guide** nella preview di OBS, mai in uscita: righelli accanto alla preview (che non ne coprono nessuna parte), guide da trascinare dai righelli, terzi, centro, aree di sicurezza e griglia; **Aggancia** porta l'elemento che stai trascinando sulla linea più vicina o sul bordo o il centro di un altro elemento.
- Ogni comando del pannello è un passo dell'annulla di OBS.
- Funziona con [FlyingLayers](https://github.com/YearNorth/flying-layers): mostra le sorgenti con i loro filtri, alla misura allargata.

Richiede OBS Studio 33.0.1 su macOS (Apple Silicon) o Windows (x64, oppure ARM64 con OBS ARM64 nativo).

SimpleTools è **gratuito e open source** (GPL-2.0-or-later), senza account né attivazione. Se ti è utile, puoi sostenerne lo sviluppo con un pagamento facoltativo su [yearnorth.com](https://yearnorth.com/it/simple-tools#get-plugin) o su [Buy Me a Coffee](https://buymeacoffee.com/yearnorth): il plugin non cambia.

## Download

Scarica l'ultima versione da [Releases](https://github.com/YearNorth/simple-tools/releases/latest):

| Sistema | File |
| --- | --- |
| macOS, Apple Silicon | `SimpleTools-<versione>-macOS-arm64.zip` |
| Windows x64 (anche Windows su ARM con OBS x64) | `SimpleTools-<versione>-Windows-x64.zip` |
| Windows su ARM con OBS ARM64 nativo | `SimpleTools-<versione>-Windows-arm64.zip` |

`SHA256SUMS.txt` elenca i checksum dei file; non è una firma digitale. Non c'è un pacchetto per Mac Intel né per Linux. Cosa è stato provato e su quale sistema: [COMPATIBILITY.md](docs/COMPATIBILITY.md).

## Installazione

**macOS.** Chiudi OBS, poi copia `simple-tools.plugin` in `~/Library/Application Support/obs-studio/plugins/`. Il pacchetto ha una firma ad hoc e non è notarizzato: se macOS lo blocca, apri **Impostazioni di Sistema → Privacy e sicurezza** e scegli **Apri comunque**, oppure esegui `xattr -cr` su `simple-tools.plugin`.

**Windows.** Chiudi OBS, poi copia la cartella `simple-tools` in `C:\ProgramData\obs-studio\plugins\`, in modo che esista `C:\ProgramData\obs-studio\plugins\simple-tools\bin\64bit\simple-tools.dll`. Con OBS portatile usa la cartella `plugins` nella sua radice. La DLL non ha la firma Authenticode.

Riavvia OBS.

## Uso

1. **Stile**: clic destro su una sorgente o una scena → **Filtri** → **+** → **SimpleTools** (il filtro Stile ha questo nome nell'elenco dei filtri). Attiva i gruppi che ti servono: Angoli arrotondati, Bordo, Ombra, Bagliore esterno, Bagliore interno, Sfocatura.
2. **Pannello**: **Pannelli → SimpleTools**. Seleziona uno o più elementi nella scena, apri **Allinea**, scegli a cosa allinearli e premi un pulsante.

La guida completa è in [italiano](docs/GUIDA_IT.md) e in [inglese](docs/GUIDE_EN.md).

Il pannello è piccolo: un pulsante per categoria apre i suoi comandi in una pagina al posto dei pulsanti, che resta aperta finché non torni indietro con la ×. Tieni il puntatore su un'icona per leggerne il nome.

| Pannello | Cosa fa |
| --- | --- |
| Allinea | Allinea a Canvas, Selezione (un elemento da solo va sul canvas) o Margini (il canvas meno un margine in pixel); a sinistra, centra in orizzontale, a destra, in alto, centra in verticale, in basso |
| Disponi | Distribuisci in orizzontale o in verticale con spazio uguale; Stessa larghezza, Stessa altezza (come il più grande); Proporzioni: ritaglia a 16:9, 4:3, 1:1, 4:5 o 9:16, oppure togli il ritaglio; Griglia, In riga, In colonna, Principale e colonna, Colonna e principale, dentro il riferimento di Allinea a, con lo **Spazio** tra gli elementi |
| Copia e incolla | Stile: Copia, Incolla. Trasformazione: Copia, Incolla, come nel menu di OBS |
| Guide | Mostra (l'occhio); Righello (con il pulsante che toglie tutte le guide), Terzi, Centro, Aree di sicurezza (93 % e 90 %), Griglia (colonne × righe), Aggancia mentre trascini |
| i | Informazioni |

| Filtro Stile | |
| --- | --- |
| Angoli arrotondati | Stesso raggio per tutti gli angoli, o uno per angolo |
| Bordo | Colore con opacità, spessore, posizione (esterno, centrato, interno) |
| Ombra | Colore con opacità, distanza, angolo della luce, morbidezza, estensione |
| Bagliore esterno, Bagliore interno | Colore con opacità, raggio, intensità |
| Sfocatura | Raggio da 0 a 200 px; la sorgente resta piena fino ai bordi |
| Allarga l'area… | Attivo: la sorgente si allarga perché niente venga tagliato, il contenuto resta al suo posto. Spento: gli effetti restano dentro la sorgente |

## Compilare dai sorgenti

I pacchetti delle release li compila e li verifica il maintainer, poi li pubblica su [Releases](https://github.com/YearNorth/simple-tools/releases) con i checksum. Il repository non ha build in CI.

Tutto si compila da un Mac con i Command Line Tools (senza Xcode): macOS contro OBS 33.0.1 installato in `/Applications/OBS.app`, Windows in cross-build con clang-cl, lld e gli SDK Microsoft scaricati da xwin. Gli hash delle dipendenze sono fissati negli script.

```sh
python3 scripts/bootstrap-macos.py
cmake -S . -B build-release-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0
cmake --build build-release-mac --parallel 6
ctest --test-dir build-release-mac
```

```sh
scripts/bootstrap-windows-cross.sh        # aggiungi "arm64" per Windows ARM64
cmake -S . -B build-release-win -DCMAKE_TOOLCHAIN_FILE=cmake/windows-clang-cl.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-release-win --parallel 6
scripts/check-windows-dll.sh build-release-win/simple-tools.dll
```

Con `-DSIMPLETOOLS_RENDER_CHECK=ON` la build per Mac crea anche `st-render-check`, che disegna i filtri con la libobs dell'OBS installato, senza la sua finestra, e controlla i pixel (`tests/render-check.cpp`).

`python3 scripts/package-release.py` crea i pacchetti e `SHA256SUMS.txt` in `release/<versione>`.

## Licenza

GPL-2.0-or-later, vedi [LICENSE](LICENSE) e [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). SimpleTools è un prodotto di YearNorth, progetto indipendente non affiliato a OBS Studio. OBS e i relativi marchi appartengono ai rispettivi titolari.
