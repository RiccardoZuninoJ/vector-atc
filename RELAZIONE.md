# Vector ATC
Progetto C++17 con SFML 3.0.0 per l'esame di Fondamenti di Computer Grafica, presso l'Università degli Studi di Genova.

## Introduzione
Vector ATC è un'applicazione di grafica interattiva 2D che vuole simulare un radar per il controllo del traffico aereo, in modo simile a quello delle torri di controllo degli aeroporti.

L'idea nasce dal mio interesse per l'aviazione e per il settore aeronautico. L'obiettivo finale è quello di permettere all'utente di visualizzare e gestire un numero di aeromobili all'interno di uno spazio aereo simulato, potendo intervenire su direzione, velocità ed altitudine.

Sebbene alcuni dati siano simili a quelli reali aeronautici, ho voluto costruire un modello semplificato, concentrandomi di più sugli aspetti grafici.

L'applicazione è sviluppata in C++17 con la libreria SFML 3.0.0. Per la compilazione utilizza CMake, e lo sviluppo viene tracciato con Git e script fornito durante il corso.

Ho voluto anche rendere disponibile l'applicazione sul mio profilo GitHub: https://github.com/RiccardoZuninoJ/vector-atc

## Tappe
### Tappa 01 - Configurazione iniziale
Come punto di partenza ho utilizzato il template del secondo laboratorio guidato (02_draw-shapes_template.zip).
Ho modificato il file CMakeLists.txt per adeguare il nome dell'applicazione e del progetto, mantenendo l'acquisizione della libreria SFML come era presente nel template.

Ho definito una palette di colori ispirata alle rappresentazioni radar, impostato il limite di FPS a 60 e aggiunto la possibilità di chiudere l'applicazione con il tasto ESC.

In questa tappa non è presente nessun elemento della simulazione. 

Il funzionamento dell'ambiente non ha avuto alcun problema e così ho creato una base iniziale per le tappe successive.

**Il risultato della prima tappa** 

![Finestra iniziale](docs/images/01.png)

### Tappa 02 - Disegno del Radar
In questa tappa ho realizzato i primi elementi grafici.
Sono partito dalla griglia cartesiana, 4 anelli concentrici e una simil-pista aeroportuale.

La griglia cartesiana è rappresentata con un sf::VertexArray di tipo sf::PrimitiveType::Lines con distanza di 80 unità tra le linee. Gli anelli sono realizzati con sf::CircleShape con riempimento trasparente (per non coprire la griglia).
La pista è rappresentata con uno sf::RectangleShape di dimensioni 130x16 unità ruotato di -35 gradi.

La difficoltà più grande di questa tappa è stata il centraggio della griglia rispetto agli altri elementi grafici. Per risolverla ho calcolato l'offset delle linee in funzione del centro della finestra, con std::fmod.

Per la rappresentazione dei segni sulla pista ho utilizzato la stessa trasformazione geometrica del rettangolo principale, così da posizionare correttamente i singoli segmenti anche in presenza di una rotazione.

**Risultato della seconda tappa**

![Finestra con pista](docs/images/02.png)


### Tappa 03 - Rappresentazione degli aeromobili
Ho introdotto la struttura Aircraft, contenente:
- identificativo dell'aeromobile
- posizione bidimensionale
- direzione
- velocità
- altitudine

Ciascun aeromobile viene rappresentato graficamente con un triangolo (sf::ConvexShape) orientato verso la sua direzione.
Accanto al simbolo ho aggiunto un'etichetta contenente identificativo, altitudine in piedi, e velocità in nodi con il font DejaVu Sans Mono.

In questa fase ho anche modificato il sistema di riferimento dell'applicazione usando sf::View. Invece di usare le coordinate della finestra ho introdotto un sistema di coordinate centrato nell'origine (0, 0). 
Questa modifica ha consentito di mantenere le posizioni rispetto alla pista anche quando la finestra viene ridimensionata.

Finestra con aeromobili ed etichetta:
![Finestra con aeromobili ed etichetta](docs/images/03-1.png)

Finestra con aeromobili ed etichette ridimensionata:
![alt text](docs/images/03-2.png)

### Tappa 04 - Simulazione del movimento

In questa tappa ho implementato il movimento degli aeromobili in base alla loro velocità e direzione.
Per poter utilizzare la velocità in nodi ho definito la conversione in 8 unità grafiche per miglio nautico.
La velocità viene quindi divisa per 3600 e moltiplicata per 8 (fattore di unità per miglio nautico), ottenendo una velocità in unità/s.

Il vettore velocità viene calcolato utilizzando seno e coseno della direzione dell'aeromobile, convertita in radianti.
Ho scelto di usare la convenzione aeronautica secondo cui 0 gradi corrispondono al nord e 90 all'est. Inoltre, ho dovuto tener conto che l'asse Y in SFML cresce verso il basso.

Per rendere il movimento indipendente dal framerate (che potrebbe calare) ho utilizzato l'oggetto sf::Clock, attraverso il quale calcolo il tempo trascorso tra due iterazioni del ciclo principale (delta time).

Ad ogni aggiornamento la posizione dell'aeromobile viene modificata in funzione del vettore velocità e del tempo trascorso. 

Ho introdotto la costante TIME_SCALE per accelerare il tempo della simulazione che altrimenti risulterebbe troppo lenta. Ho impostato questo valore di default a 30 (ogni secondo reale corrisponde a 30 simulati). Il fattore viene applicato al deltaTime per calcolare il tempo trascorso nella simulazione.

### Tappa 05 - Selezione e controllo degli aeromobili

In questa tappa ho aggiunto la possibilità di interagire con gli aeromobili attraverso mouse e tastiera. 

Per selezionare un aeromobile ho deciso di usare la distanza euclidea tra la posizione del cursore e quella di ciascun aeromobile. Premendo col tasto sinistro del mouse viene selezionato l'aeromobile più vicino al cursore entro un raggio di 15 unità. Per confrontare la posizione del cursore e quella degli aerei ho utilizzato la funzione mapPixelToCoords, convertendo le coordinate del mouse da pixel a coordinate del mondo simulato.

Per memorizzare l'indice dell'aeromobile selezionato ho utilizzato std::optional nello stato.
L'aeromobile selezionato viene evidenziato in bianco e circondato da un anello.
![Aeromobile selezionato](docs/images/05-1.png)

Ho introdotto dei comandi da tastiera per modificare velocità e direzione dell'aeromobile selezionato. Inoltre, ho aggiunto la possibilità di mettere in pausa la simulazione (premendo spazio).

Nella parte inferiore della finestra ho aggiunto un pannello (usando una sf::View separata da quella del radar) nel quale vengono mostrati lo stato della simulazione e i comandi disponibili.

![Finestra con pannello](docs/images/05-2.png)

![Pannello con aereo selezionato](docs/images/05-3.png)

![Pannello con simulazione in pausa](docs/images/05-4.png)

### Tappa 06 - Movimento verticale e profilo di quota

In questa tappa ho aggiunto la possibilità di modificare l'altitudine di ogni aereo.

Ho esteso la struct Aircraft aggiungendo:
- targetAltitude, ovvero l'altitudine da raggiungere;
- vSpeed: velocità verticale espressa in piedi al minuto.

Ogni aereo ha vicino all'altitudine anche una stringa, che può essere "LVL", se l'aereo è a quota obiettivo e la mantiene, "CLB" se sta salendo, "DES" se sta scendendo.

![LVL](docs/images/06-1.png)
![CLB](docs/images/06-2.png)
![DES](docs/images/06-3.png)

Con i tasti W ed S l'utente può modificare l'obiettivo (targetAltitude) di 1000 piedi per volta, entro i limiti definiti nelle costanti.

In questo modo, l'aereo salirà o scenderà con una velocità verticale di 1500 piedi al minuto fino al raggiungimento della quota obiettivo.
Una volta arrivati alla quota stabilita, l'aeromobile mantiene la quota assegnata.

Ho poi introdotto una nuova schermata, visitabile premendo il tasto V. Questa schermata rappresenta graficamente il profilo verticale previsto dell'aeromobile.
Il grafico presente nella schermata del Vertical Profile ha sull'asse orizzontale il tempo in minuti e sull'asse verticale l'altitudine attuale in piedi. Attraverso una linea spezzata viene rappresentata la salita o discesa prevista e mantenimento dell'altitudine obiettivo.
Per evitare che l'aeromobile superi la quota obiettivo ad ogni aggiornamento verifico se la distanza verticale è inferiore o uguale alla variazione di altitudine prevista per l'iterazione corrente.

![Vertical profile con aereo in salita](docs/images/06-4.png)
![Vertical profile con aereo in discesa](docs/images/06-5.png)

Ho ridotto il TIME_SCALE dalle costanti a 10 per rendere la simulazione più gestibile.

### Tappa 07 - Zoom e pan

In questa tappa ho introdotto la possibilità di ingrandire e spostarsi nella visuale dell'area radar.

Per lo zoom ho scelto di usare la rotellina del mouse, modificando le dimensioni della sf::View senza modificare le coordinate degli elementi presenti.

Lo zoom è centrato sulla posizione del cursore per agevolare l'utente nell'ingrandire l'area voluta. Per ottenere questo risultato ho calcolato le coordinate del mondo corrispondenti alla posizione del mouse prima e dopo lo zoom, per poi traslare la vista della differenza tra le due posizioni.

Lo zoom è limitato tra 50% e 500%.

Tenendo premuto il tasto destro del mouse si può spostare la visuale.
Per calcolare lo spostamento della visuale converto le coordinate del mouse precedenti e corrente in coordinate del mondo.

Ho dovuto modificare la funzione che disegna la griglia per calcolare le linee da rappresentare in funzione della porzione di mondo visibile.

Il pannello in basso non viene intaccato, essendo su una View separata.

Ho aggiunto anche la funzionalità di ripristinare la visuale premendo il tasto R.

![Zoom indietro](docs/images/07-1.png)
![Zoom avanti](docs/images/07-2.png)
![Zoom e pan](docs/images/07-3.png)

