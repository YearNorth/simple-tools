# SimpleTools · guida utente

SimpleTools aggiunge a OBS Studio un filtro, **Stile**, e un pannello per impaginare gli elementi di una scena. Con Stile una webcam o un'immagine prende angoli arrotondati, bordo, ombra, bagliore e sfocatura senza preparare maschere o immagini in un altro programma. Il pannello **allinea**, **distribuisce** e **dispone** gli elementi, dà a più elementi la stessa larghezza o altezza, copia lo stile e la trasformazione da un elemento all'altro e disegna righelli, griglia e guide nella preview, con l'aggancio. Tutto avviene dentro OBS, senza connessione.

SimpleTools è gratuito e open source (GPL-2.0-or-later). Sostegno facoltativo su [yearnorth.com](https://yearnorth.com/it/simple-tools#get-plugin) o [Buy Me a Coffee](https://buymeacoffee.com/yearnorth).

## 1. Requisiti

- OBS Studio **33.0.1**.
- macOS 13 o successivo su **Apple Silicon**, con OBS arm64.
- Windows 10/11 **x64**, oppure Windows ARM con OBS ARM64 nativo (pacchetto `Windows-arm64`) o con OBS x64 in emulazione (pacchetto `Windows-x64`).

## 2. Installazione e aggiornamento

Chiudi OBS prima di installare o aggiornare.

**macOS**: estrai `SimpleTools-<versione>-macOS-arm64.zip` e copia `simple-tools.plugin` in `~/Library/Application Support/obs-studio/plugins/` (nel Finder: Vai → Vai alla cartella…). Il pacchetto non è notarizzato da Apple: se macOS lo blocca, in **Impostazioni di Sistema → Privacy e sicurezza** scegli **Apri comunque**, oppure nel Terminale `xattr -cr ~/Library/Application\ Support/obs-studio/plugins/simple-tools.plugin`.

**Windows**: estrai lo zip e copia la cartella `simple-tools` in `C:\ProgramData\obs-studio\plugins\`. Deve esistere `C:\ProgramData\obs-studio\plugins\simple-tools\bin\64bit\simple-tools.dll`. Con OBS portable usa la cartella `plugins` nella radice di OBS.

Per aggiornare sostituisci il plugin con la nuova versione. Le impostazioni del filtro sono salvate nella collezione di scene e restano, come le scelte del pannello.

Riavvia OBS: in **Pannelli → SimpleTools** trovi il pannello. Il pulsante **i** mostra la versione.

## 3. Una webcam con angoli arrotondati in un minuto

1. Clic destro sulla webcam → **Filtri**. In **Filtri effetti** premi **+** e scegli **SimpleTools**: è il filtro Stile.
2. In **Angoli arrotondati** imposta il **Raggio**, per esempio 24.
3. Attiva **Bordo** e scegli colore e spessore. Attiva **Ombra** se vuoi staccare la webcam dallo sfondo.
4. Chiudi la finestra dei filtri. Il contenuto della webcam resta dov'era: la sorgente si è allargata attorno a lui per fare posto a bordo e ombra (sezione 4.4).

## 4. Il filtro Stile

Stile disegna, in quest'ordine dal fondo: ombra, bagliore esterno, bordo esterno, la sorgente (sfocata, se la sfocatura è attiva), bagliore interno, bordo interno. Ogni effetto è un gruppo che si attiva con la sua casella.

### 4.1 Angoli arrotondati

Con **Stesso raggio per tutti gli angoli** un solo **Raggio** vale per i quattro angoli. Togli la spunta per dare un raggio diverso a ciascuno: per esempio 0 in basso e 24 in alto, per una webcam appoggiata al bordo dello schermo. Il raggio si misura in pixel della sorgente, prima del ridimensionamento nella scena.

### 4.2 Bordo, ombra e bagliore

- **Bordo**: colore, **Spessore** e **Posizione**. **Esterno** sta fuori dal contenuto, **Interno** copre il bordo del contenuto, **Centrato** sta a metà.
- **Ombra**: colore con trasparenza, **Distanza**, **Angolo**, **Morbidezza** ed **Estensione**. L'angolo dice da dove arriva la luce: 90° dall'alto, quindi l'ombra cade in basso.
- **Bagliore esterno** e **Bagliore interno**: colore, **Raggio** e **Intensità**. Il raggio dice fin dove arriva il bagliore, l'intensità quanto è forte: 100 % è normale, meno lo rende più tenue, fino al 300 % diventa pieno più lontano dal bordo.

Bordo, ombra e bagliore seguono gli angoli arrotondati e anche la trasparenza della sorgente: su un logo PNG il bordo segue la forma del logo.

### 4.3 Sfocatura

Attiva **Sfocatura** e scegli il **Raggio**, da 0 a 200 pixel. È una sfocatura gaussiana della sorgente, fatta prima degli angoli e degli effetti: una webcam sfocata ha comunque gli angoli netti e il bordo pulito. Una sorgente piena resta piena fino ai bordi, senza sfumare verso il trasparente. Con raggi grandi la sfocatura lavora su un'immagine ridotta, così resta leggera anche su un 4K.

### 4.4 Allarga l'area

Con **Allarga l'area per bordo, ombra e bagliore** attivo (così è all'inizio) la sorgente riceve lo spazio che serve agli effetti, così non vengono tagliati ai bordi. SimpleTools corregge la posizione dell'elemento in tutte le scene dove compare, perché il contenuto non si sposti; con un riquadro di delimitazione (Bounding box) allarga anche il riquadro. Se disattivi, nascondi o togli il filtro, la correzione si annulla.

Disattiva **Allarga l'area** su una sorgente che riempie tutto lo schermo: lì lo spazio in più finirebbe fuori dal canvas, e gli effetti restano dentro il contenuto.

### 4.5 Ritaglio

Se ritagli l'elemento (Alt mentre trascini un bordo nella preview, oppure **Modifica trasformazione**), angoli arrotondati, bordo, ombra e bagliore vanno attorno alla parte che resta, anche sui lati tagliati. Il contenuto non si sposta e il ritaglio toglie gli stessi pixel di sempre.

Ogni elemento segue il suo ritaglio: la stessa sorgente, o la stessa scena annidata, può comparire ritagliata in una scena e intera in un'altra. Dove è mostrata da sola (in Program, nel Multiview, in un proiettore, nell'anteprima dei filtri) è sempre intera.

Stile deve essere l'ultimo filtro attivo della sorgente: un filtro dopo di lui la disegna senza il ritaglio dell'elemento, e allora il ritaglio taglia bordo e ombra come in OBS senza SimpleTools.

Nelle transizioni di OBS l'elemento resta com'è nella scena. Con FlyingLayers serve la 1.0.1 o successiva: con le versioni prima, durante il volo gli angoli sul lato ritagliato spariscono e tornano a fine transizione.

## 5. Il pannello

Il pannello lavora sugli elementi selezionati nella scena in modifica: la scena in Preview se lo Studio Mode è attivo, altrimenti quella in Program. Un riquadro in fondo al pannello, sempre nello stesso posto, dice quanti elementi sono selezionati e in quale scena.

Il pannello è piccolo: quattro pulsanti quadrati uno sotto l'altro, con il nome accanto, **Allinea**, **Disponi**, **Copia e incolla** e **Guide**, e a destra il pulsante **i**. Ogni pulsante apre la **pagina** della sua categoria, che prende il posto dei pulsanti dentro il pannello. La pagina resta aperta mentre lavori in OBS, così puoi provare più disposizioni di fila; la **×** in alto a destra (o Esc) riporta ai quattro pulsanti. Sotto la pagina il pannello dice sempre quanti elementi sono selezionati. Se il pannello è più basso della pagina, la pagina scorre in verticale dentro il pannello: la finestra di OBS non cambia misura. La rotellina sopra un campo numerico fa scorrere il pannello; per cambiare il numero con la rotellina, prima fai clic nel campo. Tieni il puntatore su un'icona per leggerne il nome e cosa fa.

### 5.1 Allinea

La pagina **Allinea** ha:

- **Allinea a**, il riferimento, con tre icone; accanto c'è il nome di quello scelto:
  - **Canvas**: tutta l'immagine.
  - **Selezione**: il riquadro attorno agli elementi selezionati. Un elemento da solo va sul canvas.
  - **Margini**: il canvas meno il **Margine**, 40 pixel all'inizio. Il campo Margine è attivo solo con Margini. Utile per tenere i loghi lontani dal bordo.
- **Allinea**: sei pulsanti che allineano a sinistra, al centro in orizzontale, a destra, in alto, al centro in verticale e in basso.

Il riferimento vale anche per Distribuisci e Disponi. SimpleTools misura sempre il **contenuto** degli elementi: la sorgente senza lo spazio che Stile aggiunge per ombra e bagliore. Due webcam allineate a sinistra hanno il bordo dell'immagine sulla stessa linea.

### 5.2 Disponi

La pagina **Disponi** ha:

- **Distribuisci**, in orizzontale o in verticale: lo stesso spazio tra gli elementi, con il primo e l'ultimo fermi; con Canvas o Margini gli elementi vanno da un bordo all'altro. Servono almeno due elementi.
- **Dimensione**: dà a tutti gli elementi selezionati la larghezza, o l'altezza, del più grande. Gli elementi non si deformano e restano centrati dove sono.
- **Proporzioni**: ritaglia gli elementi selezionati a 16:9, 4:3, 1:1, 4:5 o 9:16. Il ritaglio è il più grande possibile con quelle proporzioni, centrato su ciò che l'elemento mostra ora: una webcam inquadrata di lato resta inquadrata così. Il contenuto non si deforma, mantiene la sua scala e resta centrato dov'era; ombra e bagliore aggiunti da Stile non contano. Le proporzioni sono quelle che vedi sul canvas. Un elemento dentro un riquadro di delimitazione lo lascia per la scala a cui è disegnato, così il riquadro non lo riadatta (con Ctrl+Z torna com'era). Il pulsante con la freccia circolare toglie il ritaglio. Con Stile come ultimo filtro, angoli, bordo e ombra seguono il nuovo ritaglio (sezione 4.5): per esempio una webcam 1:1 con angoli arrotondati. Un solo passo di annulla per tutti gli elementi.
- **Disposizione**: gli elementi si ingrandiscono o si riducono senza deformarsi, il più possibile dentro il riferimento di Allinea a; poi si avvicinano fino a stare esattamente a **Spazio** l'uno dall'altro, e il gruppo si centra.
  - **Griglia**: le righe e le colonne che rendono gli elementi più grandi. Su un canvas verticale due webcam vanno una sopra l'altra a tutta larghezza; tre quadrati su un canvas 16:9 vanno in una riga. Un'ultima riga con meno elementi si centra. Gli elementi prendono il posto nell'ordine in cui si leggono.
  - **In riga** e **In colonna**: uno accanto all'altro, o uno sopra l'altro.
  - **Principale e colonna**: l'elemento più grande a sinistra, in circa due terzi della larghezza; gli altri in colonna a destra, accanto a lui. Per esempio le slide e il relatore.
  - **Colonna e principale**: lo stesso, specchiato: la colonna a sinistra e l'elemento più grande a destra.
- **Spazio**: lo spazio tra un elemento e l'altro nelle disposizioni, 20 pixel all'inizio.

### 5.3 Copia e incolla

La pagina **Copia e incolla** ha due righe, ognuna con **Copia** e **Incolla**:

- **Stile**: seleziona un elemento con il filtro Stile e premi Copia. Poi seleziona uno o più altri elementi e premi Incolla: il loro filtro Stile prende lo stesso stile; chi non ce l'ha riceve un filtro Stile nuovo. Gli elementi che mostrano la stessa sorgente la condividono, anche nelle altre scene: il filtro è della sorgente, non della scena.
- **Trasformazione**: come **Copia trasformazione** e **Incolla trasformazione** nel menu di OBS. Copia prende posizione, dimensione, rotazione, riquadro di delimitazione e ritaglio dell'elemento selezionato; Incolla li dà agli elementi selezionati.

**Copia** è attivo con un solo elemento selezionato; **Incolla** quando hai copiato qualcosa e c'è almeno un elemento selezionato. Ciò che hai copiato resta finché OBS è aperto.

### 5.4 Gruppi, elementi bloccati e annulla

Un gruppo selezionato si sposta e si ridimensiona come un elemento solo; gli elementi selezionati dentro un gruppo si spostano da soli. Gli elementi bloccati non si spostano né cambiano misura, e il pannello lo dice. Ogni comando si annulla con **Modifica → Annulla** di OBS: anche Incolla, che rimette lo stile o la trasformazione di prima, o toglie il filtro aggiunto.

### 5.5 Guide

Nella pagina **Guide**, **Mostra** (l'occhio) mostra o nasconde tutto ciò che SimpleTools disegna nella preview. Le linee servono solo a te mentre componi: non compaiono in Program, nelle registrazioni, nelle dirette né nella fotocamera virtuale. In Studio Mode sono solo sulla Preview. Seguono lo zoom e lo scorrimento della preview. Quando accendi una voce qui sotto, anche l'occhio si accende.

Le altre righe:

- **Righello**: due righelli in pixel del canvas, in alto e a sinistra, **accanto** alla preview: la preview si stringe di poco per fargli posto, così non ne coprono nessuna parte. Accanto, il pulsante con la croce toglie tutte le guide trascinate.
- **Linee**: **Terzi** (le linee che dividono il canvas in tre), **Centro** (le due linee al centro) e **Aree di sicurezza**, due rettangoli arancioni centrati nel canvas: area azione 93 % per ciò che conta, area titoli 90 % per i testi.
- **Griglia**: accesa o spenta, con il canvas diviso in colonne × righe uguali (12 × 6 all'inizio). Le linee della griglia sono più tenui delle guide.
- **Aggancia** (la calamita): vedi sotto.

#### Trascinare le guide

Con il **Righello** acceso:

- **Nuova guida**: premi sul righello in alto e trascina verso il basso per una guida orizzontale, oppure sul righello a sinistra e trascina verso destra per una verticale.
- **Spostare una guida**: portaci sopra il puntatore, che cambia forma, e trascinala. Con Aggancia acceso si ferma sulle linee vicine; altrimenti su un pixel intero.
- **Togliere una guida**: trascinala di nuovo su un righello o fuori dal canvas; mentre stai per toglierla diventa più tenue. Per toglierle tutte, usa la croce accanto a Righello.

Ogni guida è segnata in blu anche sul righello.

#### Aggancio

Con **Aggancia** acceso, **mentre trascini** un elemento nella preview il suo bordo o il suo centro si aggancia alla linea più vicina, quando è a meno di 8 pixel dello schermo: i bordi e il centro del canvas, la griglia, le guide, le aree di sicurezza e i bordi e i centri degli altri elementi visibili. Griglia e guide attirano solo quando sono mostrate.

- Tieni premuto **Ctrl** (**Cmd** su Mac) per trascinare senza agganciare, come con l'aggancio di OBS.
- Più elementi trascinati insieme si agganciano come un blocco solo.
- Un elemento ridimensionato o ruotato non viene agganciato.
- **Modifica → Annulla** riporta l'elemento dove era prima del trascinamento, in un passo solo.
- L'aggancio di OBS (Impostazioni → Generali → Aggancio) continua a funzionare. I due possono lavorare insieme; se ti danno fastidio, spegnine uno.

Le guide dipendono da come è fatta all'interno la preview di OBS, perciò funzionano solo con le versioni di OBS verificate (dalla 31 alla 33). Con altre versioni il pannello dice che non sono disponibili; il resto di SimpleTools funziona lo stesso.

## 6. Con FlyingLayers

FlyingLayers disegna le sorgenti con i loro filtri. Una webcam con Stile resta arrotondata, con bordo e ombra, dentro una scena di FlyingLayers. Non è ancora provato nell'uso reale (vedi [COMPATIBILITY.md](COMPATIBILITY.md)).

FlyingLayers non anima lo Stile: il filtro appartiene alla sorgente, quindi la stessa sorgente ha lo stesso stile in tutte le scene e durante il volo non cambia.

## 7. Dove sono i dati

Le impostazioni del filtro Stile sono salvate **nella collezione di scene di OBS**, con la sorgente. Nella cartella di configurazione di OBS, in `plugin_config/simple-tools/`, ci sono le scelte del pannello (`panel.json`: riferimento, margine, spazio, guide, griglia e aggancio). Lo stile e la trasformazione copiati restano solo finché OBS è aperto.

I messaggi di SimpleTools nel log di OBS hanno il prefisso `[simple-tools]`.

## 8. Disinstallazione

Prima togli i filtri Stile dalle sorgenti, così la posizione degli elementi torna com'era senza lo spazio aggiunto. Poi chiudi OBS e cancella `simple-tools.plugin` (macOS) o la cartella `simple-tools` in `plugins` (Windows).

Se disinstalli lasciando i filtri, gli elementi restano spostati dello spazio che il filtro aggiungeva: OBS mostra la sorgente senza filtro e il contenuto si sposta di qualche pixel verso l'alto a sinistra.

## 9. Limiti della versione 0.2.3

- Le guide trascinate e le aree di sicurezza sono le stesse in tutte le scene.
- Disponi parte dalla misura attuale degli elementi e non ricorda la disposizione: se aggiungi un elemento, premi di nuovo la disposizione.
- Stile segue il ritaglio solo se è l'ultimo filtro attivo della sorgente (sezione 4.5).
- Lo spazio di Stile si misura in pixel della sorgente: su una sorgente ridotta molto nella scena, il bordo appare più sottile.
- Provato in OBS 33.0.1 su macOS (Apple Silicon) e su Windows 11 ARM con OBS x64 in emulazione; non ancora su un PC Windows x64 né con HDR (vedi [COMPATIBILITY.md](COMPATIBILITY.md)).

## 10. Supporto

Scrivi a info@yearnorth.com, allegando il log di OBS (Aiuto → File di log → Carica il file di log attuale) e la versione di SimpleTools.

YearNorth non è affiliato a OBS Studio. OBS e i relativi marchi appartengono ai rispettivi titolari.
