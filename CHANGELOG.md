# Changelog

## 0.2.3 — 15 dicembre 2026 · Riquadri di delimitazione / Bounding boxes

- Con «Ritaglia ai limiti» (OBS 31 e successivi) Allinea, Disponi, Stessa misura e l'aggancio misuravano l'elemento più grande di com'è disegnato; ora contano anche quel ritaglio.
- Proporzioni su un elemento dentro un riquadro di delimitazione: OBS riadattava il ritaglio al riquadro (con «Allunga» una webcam 1:1 restava 16:9, schiacciata). Ora l'elemento lascia il riquadro per la scala a cui è disegnato, e le proporzioni sono quelle che vedi sul canvas.
- Il nome di una categoria apre la pagina solo con il tasto sinistro, premuto e rilasciato sul nome.

Tutto il resto è come nella 0.2.2.

---

- With "Crop to bounds" (OBS 31 and later) Align, Arrange, Same size and snap measured the element larger than it is drawn; now they count that crop too.
- Proportions on an element in a bounding box: OBS fitted the crop back into the box (with "Stretch" a 1:1 webcam stayed 16:9, squashed). Now the element leaves the box for the scale it is drawn at, and the proportions are those you see on the canvas.
- A category's name opens its page only with the left button, pressed and released on the name.

Everything else is as in 0.2.2.

## 0.2.2 — 11 dicembre 2026 · Pagina Guide in ordine / Guides page in order

- Nella pagina Guide le scritte (Mostra, Righello, Linee, Griglia, Aggancia) erano lontane dai loro pulsanti; ora stanno accanto, come nelle altre pagine.

Tutto il resto è come nella 0.2.1.

---

- On the Guides page the names (Show, Ruler, Lines, Grid, Snap) were far from their buttons; now they sit beside them, as on the other pages.

Everything else is as in 0.2.1.

## 0.2.1 — 11 dicembre 2026 · Pannello più ordinato / A tidier panel

- I pulsanti delle categorie (Allinea, Disponi, Copia e incolla, Guide) sono quadrati con l'icona, come gli altri del pannello, con il nome accanto; anche il nome apre la pagina.
- La riga che dice in quale scena sei e quanti elementi sono selezionati sta in un riquadro in fondo al pannello, sempre nello stesso posto qualunque pagina sia aperta.

Tutto il resto è come nella 0.2.0.

---

- The category buttons (Align, Arrange, Copy and paste, Guides) are square with their icon, like the panel's other buttons, with the name beside them; the name opens the page too.
- The line that says which scene you are in and how many elements are selected is in a box at the bottom of the panel, always in the same place whatever page is open.

Everything else is as in 0.2.0.

## 0.2.0 — 11 dicembre 2026 · Proporzioni e Disponi più preciso / Proportions and a more precise Arrange

- **Ritaglia a proporzione.** Nella pagina Disponi, la riga **Proporzioni** ritaglia gli elementi selezionati a 16:9, 4:3, 1:1, 4:5 o 9:16, e la freccia circolare toglie il ritaglio. Il ritaglio è il più grande possibile con quelle proporzioni, centrato su ciò che l'elemento mostra ora; il contenuto non si deforma, mantiene la scala e resta centrato dov'era. Con Stile come ultimo filtro, angoli, bordo e ombra seguono il nuovo ritaglio. Un solo passo di annulla.
- **Disponi rispetta lo Spazio.** Le disposizioni mettevano ogni elemento al centro di una casella: quando la casella aveva proporzioni diverse dall'elemento, tra un elemento e l'altro restava più spazio di quello scelto (per esempio circa 190 px invece di 20 tra due webcam in Principale e colonna). Ora gli elementi stanno esattamente a Spazio l'uno dall'altro e il gruppo si centra.
- **Griglia sceglie righe e colonne** che rendono gli elementi più grandi, invece di usare sempre una griglia il più possibile quadrata: su un canvas verticale due webcam vanno una sopra l'altra a tutta larghezza, tre quadrati su un canvas 16:9 in una riga.
- Nel pannello i pulsanti delle categorie (Allinea, Disponi, Copia e incolla, Guide) stanno in colonna, uno sotto l'altro.
- Il filtro si chiama **SimpleTools** nell'elenco dei filtri di OBS. I filtri già aggiunti mantengono il loro nome e funzionano come prima.

Le scene e le impostazioni esistenti restano valide.

---

- **Crop to proportions.** On the Arrange page, the **Proportions** row crops the selected elements to 16:9, 4:3, 1:1, 4:5 or 9:16, and the circular arrow removes the crop. The crop is the largest with those proportions, centred on what the element shows now; the content is not distorted, keeps its scale and stays centred where it was. With Style as the last filter, corners, stroke and shadow follow the new crop. One undo step.
- **Arrange keeps to the Spacing.** The layouts put each element in the middle of a cell: when the cell's proportions differed from the element's, more space than chosen was left between elements (for example about 190 px instead of 20 between two webcams in Main and column). Now the elements are exactly the Spacing apart and the group is centred.
- **Grid chooses the rows and columns** that make the elements largest, instead of always the squarest grid: on a vertical canvas two webcams go one above the other at full width, three squares on a 16:9 canvas in one row.
- In the panel the category buttons (Align, Arrange, Copy and paste, Guides) are in a column, one under the other.
- The filter is called **SimpleTools** in OBS's list of filters. Filters already added keep their name and work as before.

Existing scenes and settings stay valid.

## 0.1.2 — 10 dicembre 2026 · Pulsanti leggibili / Readable buttons

- I nomi dei pulsanti del pannello (Allinea, Disponi, Copia e incolla, Guide) erano grigi come se fossero spenti; ora sono chiari come le loro icone.

---

- The panel's button names (Align, Arrange, Copy and paste, Guides) were grey as if they were off; now they are as bright as their icons.

## 0.1.1 — 9 dicembre 2026 · Stile e ritaglio / Style and crop

- **Stile segue il ritaglio dell'elemento.** Con un elemento ritagliato, angoli arrotondati, bordo, ombra e bagliore vanno attorno alla parte che resta, anche sui lati tagliati; prima il ritaglio li tagliava via. Il contenuto non si sposta. Ogni elemento segue il suo ritaglio, anche con ritagli diversi della stessa sorgente o di una scena annidata; dove la sorgente è mostrata da sola (Program, Multiview, proiettori) resta intera. Serve che Stile sia l'ultimo filtro attivo. Anche in volo con FlyingLayers 1.0.1.
- **Allinea e Disponi** misurano il contenuto ritagliato, senza lo spazio degli effetti.
- **Aggancio più fluido.** Trascinando un elemento vicino a una linea, a volte un fotogramma lo mostrava nel punto non agganciato e il movimento scattava. Ora ogni spostamento è disegnato già agganciato, anche dentro i gruppi.
- Le pagine del pannello non ripetono più il titolo della categoria: la × per tornare ai pulsanti sta a destra della prima riga, e la pagina è più bassa di una riga.

---

- **Style follows the element's crop.** With a cropped element, rounded corners, stroke, shadow and glow go round the part that is left, on the cut sides too; before, the crop cut them off. The content does not move. Each element follows its own crop, with different crops of the same source or of a nested scene too; where the source is shown by itself (Program, Multiview, projectors) it stays whole. Style must be the last active filter. In flight with FlyingLayers 1.0.1 too.
- **Align and Arrange** measure the cropped content, without the effects' room.
- **Smoother snapping.** Dragging an element near a line, a frame sometimes showed it where it was before the snap, and the movement jerked. Now each move is drawn already snapped, inside groups too.
- The panel's pages no longer repeat the category's title: the × that goes back to the buttons sits on the right of the first row, and the page is one row shorter.

## 0.1.0 — 9 dicembre 2026 · Prima versione / First release

- **Filtro Stile**, l'unico filtro del plugin, per sorgenti e scene: sfocatura, angoli arrotondati (lo stesso raggio per tutti o uno per angolo), bordo esterno, centrato o interno, ombra (colore, distanza, angolo della luce, morbidezza, estensione), bagliore esterno e bagliore interno, con raggio e intensità. Tutti gli effetti in un filtro solo, calcolati insieme sulla GPU dalla forma della sorgente: il bordo segue anche gli angoli arrotondati e le parti trasparenti, per esempio di un logo.
- **Il contenuto resta al suo posto.** Bordo, ombra e bagliore escono dalla sorgente: il filtro la allarga dello spazio che serve e sposta indietro i suoi elementi in tutte le scene, anche dentro i gruppi, ruotati, ridimensionati o con un riquadro di delimitazione. Se disattivi o togli il filtro, posizione e misura tornano quelle di prima. Con **Allarga l'area** spento gli effetti restano dentro la sorgente e niente si sposta.
- **Sfocatura** nel filtro Stile: gaussiana, con raggio da 0 a 200 px, prima degli angoli e degli effetti. Una sorgente piena resta piena fino ai bordi. Oltre gli 8 px si calcola a una misura ridotta, che costa meno alla GPU e dà lo stesso risultato.
- **Pannello SimpleTools** (**Pannelli → SimpleTools**), sugli elementi selezionati nella scena in modifica (in Studio Mode, quella in Preview): quattro pulsanti, **Allinea**, **Disponi**, **Copia e incolla** e **Guide**. Ognuno apre la pagina della sua categoria al posto dei pulsanti, dentro il pannello; resta aperta mentre lavori e la × o Esc riportano ai pulsanti. Se il pannello è più basso della pagina, la pagina scorre in verticale e la finestra di OBS non cambia misura. Icone SVG con il nome e la spiegazione quando ci tieni sopra il puntatore. Ogni comando si annulla con **Modifica → Annulla** di OBS; gli elementi bloccati non si spostano.
- **Allinea** al canvas, alla selezione o al canvas meno un margine: a sinistra, al centro, a destra, in alto, in mezzo, in basso. Conta il contenuto della sorgente, senza lo spazio che Stile aggiunge per ombra e bagliore.
- **Disponi**: Distribuisci in orizzontale o in verticale con spazio uguale; **Stessa larghezza** e **Stessa altezza**, come il più grande; Griglia, In riga, In colonna, Principale e colonna, Colonna e principale. Gli elementi si ingrandiscono o si riducono senza deformarsi e vanno in caselle dentro il riferimento di Allinea, con uno spazio a scelta tra le caselle.
- **Copia e incolla**: lo **stile** di un elemento su altri (il loro filtro Stile lo prende, o se ne aggiunge uno) e la **trasformazione** (posizione, dimensione, rotazione, riquadro di delimitazione, ritaglio), come nel menu di OBS. Copia è attivo con un elemento selezionato, Incolla quando c'è qualcosa di copiato.
- **Guide** disegnate sopra la preview di OBS, mai in Program né nelle uscite: righelli in pixel del canvas accanto alla preview, che non ne coprono nessuna parte; guide trascinate dai righelli, spostate e tolte trascinandole, oppure tutte insieme con un pulsante; terzi, centro, aree di sicurezza (93 % e 90 %), griglia a colonne × righe. **Aggancia mentre trascini**: l'elemento trascinato si aggancia a canvas, griglia, guide e bordi e centri degli altri elementi; Ctrl (Cmd su Mac) per non agganciare; un solo passo di annulla. Solo con OBS dalla 31 alla 33.
- Con FlyingLayers le sorgenti si muovono con i loro filtri, alla misura allargata.
- Le scelte del pannello restano in `plugin_config/simple-tools/panel.json`.

---

- **Style filter**, the plugin's only filter, for sources and scenes: blur, rounded corners (one radius for all or one per corner), stroke outside, centred or inside, drop shadow (colour, distance, angle of the light, softness, spread), outer glow and inner glow, with radius and intensity. All the effects in one filter, computed together on the GPU from the source's shape: the stroke also follows rounded corners and transparent parts, of a logo for example.
- **The content stays where it is.** Stroke, shadow and glow reach outside the source: the filter grows it by the room they need and moves its items back in every scene, inside groups too, rotated, scaled or with a bounding box. Turning the filter off or removing it puts position and size back. With **Grow the area** off the effects stay inside the source and nothing moves.
- **Blur** in the Style filter: Gaussian, with a radius from 0 to 200 px, before the corners and the effects. A solid source stays solid to its edges. Past 8 px it is computed at a smaller size, which costs the GPU less and looks the same.
- **SimpleTools panel** (**Docks → SimpleTools**), on the elements selected in the scene being edited (in Studio Mode, the Preview's): four buttons, **Align**, **Arrange**, **Copy and paste** and **Guides**. Each opens its category's page in the buttons' place, inside the panel; it stays open while you work and its × or Esc goes back to the buttons. When the panel is shorter than the page, the page scrolls vertically and OBS's window does not change size. SVG icons, each with its name and an explanation when you hold the pointer over it. Each command is undone with OBS's **Edit → Undo**; locked elements do not move.
- **Align** to the canvas, the selection or the canvas less a margin: left, centre, right, top, middle, bottom. The source's content counts, without the room Style adds for shadow and glow.
- **Arrange**: Distribute horizontally or vertically with equal spacing; **Same width** and **Same height**, as the largest; Grid, In a row, In a column, Main and column, Column and main. Elements scale up or down without distortion and go into cells inside the Align reference, with a gap of your choice between cells.
- **Copy and paste**: an element's **style** onto others (their Style filter takes it, or one is added) and its **transform** (position, size, rotation, bounding box, crop), as in OBS's menu. Copy is active with one element selected, Paste once something is copied.
- **Guides** drawn over OBS's preview, never in Program or the outputs: rulers in canvas pixels beside the preview, never covering any of it; guides dragged from the rulers, moved and removed by dragging, or all at once with a button; thirds, centre, safe areas (93 % and 90 %), a columns × rows grid. **Snap while dragging**: the dragged element snaps to the canvas, the grid, the guides and the other elements' edges and centres; Ctrl (Cmd on a Mac) to skip it; one undo step. Only with OBS 31 to 33.
- With FlyingLayers the sources move with their filters, at the grown size.
- The panel's choices are kept in `plugin_config/simple-tools/panel.json`.
