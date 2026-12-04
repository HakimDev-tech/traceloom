#include "traceloom/Localization.hpp"

#include <array>
#include <string>
#include <utility>

namespace traceloom::content {
namespace {
struct Entry final { std::string_view source;std::array<std::string_view,6> translated; };
constexpr std::array kEntries{
 Entry{"CONTINUE",{"متابعة","CONTINUER","CONTINUE","CONTINUAR","FORTSETZEN","CONTINUA"}},
 Entry{"HOW TO PLAY",{"طريقة اللعب","COMMENT JOUER","HOW TO PLAY","CÓMO JUGAR","SPIELANLEITUNG","COME GIOCARE"}},
 Entry{"LEVEL SELECT",{"اختيار المرحلة","CHOIX DU NIVEAU","LEVEL SELECT","SELECCIÓN DE NIVEL","LEVELAUSWAHL","SELEZIONE LIVELLO"}},
 Entry{"OPTIONS",{"الإعدادات","OPTIONS","OPTIONS","OPCIONES","OPTIONEN","OPZIONI"}},
 Entry{"CREDITS",{"الاعتمادات","CRÉDITS","CREDITS","CRÉDITOS","MITWIRKENDE","CREDITI"}},
 Entry{"QUIT",{"خروج","QUITTER","QUIT","SALIR","BEENDEN","ESCI"}},
 Entry{"BACK",{"رجوع","RETOUR","BACK","VOLVER","ZURÜCK","INDIETRO"}},
 Entry{"RESUME",{"استئناف","REPRENDRE","RESUME","REANUDAR","FORTFAHREN","RIPRENDI"}},
 Entry{"RESTART LEVEL",{"إعادة المرحلة","RECOMMENCER LE NIVEAU","RESTART LEVEL","REINICIAR NIVEL","LEVEL NEUSTARTEN","RIAVVIA LIVELLO"}},
 Entry{"SAVE GAME",{"حفظ اللعبة","SAUVEGARDER","SAVE GAME","GUARDAR PARTIDA","SPIEL SPEICHERN","SALVA PARTITA"}},
 Entry{"LOAD GAME",{"تحميل اللعبة","CHARGER","LOAD GAME","CARGAR PARTIDA","SPIEL LADEN","CARICA PARTITA"}},
 Entry{"MAIN MENU",{"القائمة الرئيسية","MENU PRINCIPAL","MAIN MENU","MENÚ PRINCIPAL","HAUPTMENÜ","MENU PRINCIPALE"}},
 Entry{"PAUSED",{"متوقف مؤقتًا","EN PAUSE","PAUSED","EN PAUSA","PAUSIERT","IN PAUSA"}},
 Entry{"CANCEL",{"إلغاء","ANNULER","CANCEL","CANCELAR","ABBRECHEN","ANNULLA"}},
 Entry{"CONFIRM",{"تأكيد","CONFIRMER","CONFIRM","CONFIRMAR","BESTÄTIGEN","CONFERMA"}},
 Entry{"CHAPTER SELECT",{"اختيار الفصل","CHOIX DU CHAPITRE","CHAPTER SELECT","SELECCIÓN DE CAPÍTULO","KAPITELAUSWAHL","SELEZIONE CAPITOLO"}},
 Entry{"THREAD COMPLETE",{"اكتمل المسار","FIL TERMINÉ","THREAD COMPLETE","HILO COMPLETADO","FADEN ABGESCHLOSSEN","FILO COMPLETATO"}},
 Entry{"NEXT LEVEL",{"المرحلة التالية","NIVEAU SUIVANT","NEXT LEVEL","SIGUIENTE NIVEL","NÄCHSTES LEVEL","LIVELLO SUCCESSIVO"}},
 Entry{"REPLAY",{"إعادة","REJOUER","REPLAY","REPETIR","WIEDERHOLEN","RIGIOCA"}},
 Entry{"LEVEL",{"المرحلة","NIVEAU","LEVEL","NIVEL","LEVEL","LIVELLO"}},
 Entry{"OBJECTIVE",{"الهدف","OBJECTIF","OBJECTIVE","OBJETIVO","ZIEL","OBIETTIVO"}},
 Entry{"ECHOES",{"الأصداء","ÉCHOS","ECHOES","ECOS","ECHOS","ECHI"}},
 Entry{"ECHO TRACKS",{"مسارات الصدى","PISTES D’ÉCHO","ECHO TRACKS","PISTAS DE ECO","ECHO-SPUREN","TRACCE ECO"}},
 Entry{"RECORDING TRACK",{"تسجيل المسار","ENREGISTREMENT","RECORDING TRACK","GRABANDO RUTA","SPUR WIRD AUFGEZEICHNET","REGISTRAZIONE TRACCIA"}},
 Entry{"ECHO ADDED - PLAYBACK RESET",{"تمت إضافة الصدى - إعادة التشغيل","ÉCHO AJOUTÉ - REPRISE AU DÉBUT","ECHO ADDED - PLAYBACK RESET","ECO AÑADIDO - REINICIO","ECHO HINZUGEFÜGT - NEUSTART","ECO AGGIUNTO - RIAVVIO"}},
 Entry{"ACTION BLOCKED",{"الحركة محظورة","ACTION BLOQUÉE","ACTION BLOCKED","ACCIÓN BLOQUEADA","AKTION BLOCKIERT","AZIONE BLOCCATA"}},
 Entry{"COMMAND REJECTED",{"تم رفض الأمر","COMMANDE REFUSÉE","COMMAND REJECTED","ORDEN RECHAZADA","BEFEHL ABGELEHNT","COMANDO RIFIUTATO"}},
 Entry{"SAVE COMPLETE",{"اكتمل الحفظ","SAUVEGARDE TERMINÉE","SAVE COMPLETE","GUARDADO COMPLETADO","SPEICHERN ABGESCHLOSSEN","SALVATAGGIO COMPLETATO"}},
 Entry{"SAVE FAILED",{"فشل الحفظ","ÉCHEC DE LA SAUVEGARDE","SAVE FAILED","ERROR AL GUARDAR","SPEICHERN FEHLGESCHLAGEN","SALVATAGGIO NON RIUSCITO"}},
 Entry{"LANGUAGE",{"اللغة","LANGUE","LANGUAGE","IDIOMA","SPRACHE","LINGUA"}},
 Entry{"DISPLAY MODE",{"وضع العرض","MODE D’AFFICHAGE","DISPLAY MODE","MODO DE PANTALLA","ANZEIGEMODUS","MODALITÀ SCHERMO"}},
 Entry{"RESOLUTION",{"الدقة","RÉSOLUTION","RESOLUTION","RESOLUCIÓN","AUFLÖSUNG","RISOLUZIONE"}},
 Entry{"WINDOWED",{"نافذة","FENÊTRÉ","WINDOWED","VENTANA","FENSTER","FINESTRA"}},
 Entry{"BORDERLESS",{"بلا حدود","SANS BORDURE","BORDERLESS","SIN BORDES","RANDLOS","SENZA BORDI"}},
 Entry{"FULLSCREEN",{"ملء الشاشة","PLEIN ÉCRAN","FULLSCREEN","PANTALLA COMPLETA","VOLLBILD","SCHERMO INTERO"}},
 Entry{"MASTER VOLUME",{"الصوت الرئيسي","VOLUME GÉNÉRAL","MASTER VOLUME","VOLUMEN GENERAL","GESAMTLAUTSTÄRKE","VOLUME GENERALE"}},
 Entry{"SFX VOLUME",{"مستوى المؤثرات","VOLUME DES EFFETS","SFX VOLUME","VOLUMEN DE EFECTOS","EFFEKTVOLUMEN","VOLUME EFFETTI"}},
 Entry{"HIGH CONTRAST",{"تباين عالٍ","CONTRASTE ÉLEVÉ","HIGH CONTRAST","ALTO CONTRASTE","HOHER KONTRAST","ALTO CONTRASTO"}},
 Entry{"REDUCED MOTION",{"تقليل الحركة","MOUVEMENTS RÉDUITS","REDUCED MOTION","MOVIMIENTO REDUCIDO","REDUZIERTE BEWEGUNG","MOVIMENTO RIDOTTO"}},
 Entry{"ON",{"تشغيل","ACTIVÉ","ON","ACTIVADO","EIN","ATTIVO"}},
 Entry{"OFF",{"إيقاف","DÉSACTIVÉ","OFF","DESACTIVADO","AUS","DISATTIVO"}},
 Entry{"AVAILABLE",{"متاح","DISPONIBLE","AVAILABLE","DISPONIBLE","VERFÜGBAR","DISPONIBILE"}},
 Entry{"LOCKED",{"مغلق","VERROUILLÉ","LOCKED","BLOQUEADO","GESPERRT","BLOCCATO"}},
 Entry{"CLEARED",{"مكتمل","TERMINÉ","CLEARED","COMPLETADO","ABGESCHLOSSEN","COMPLETATO"}},
 Entry{"RECORD A PATH",{"سجّل مسارًا","ENREGISTRER UN PARCOURS","RECORD A PATH","GRABA UNA RUTA","EINEN PFAD AUFZEICHNEN","REGISTRA UN PERCORSO"}},
 Entry{"REACH THE EXIT",{"صل إلى المخرج","ATTEINDRE LA SORTIE","REACH THE EXIT","LLEGA A LA SALIDA","ERREICHE DEN AUSGANG","RAGGIUNGI L’USCITA"}},
 Entry{"SWITCHES & DOORS",{"المفاتيح والأبواب","INTERRUPTEURS ET PORTES","SWITCHES & DOORS","INTERRUPTORES Y PUERTAS","SCHALTER UND TÜREN","INTERRUTTORI E PORTE"}},
 Entry{"PLAN IN LAYERS",{"خطّط على مراحل","PLANIFIER PAR ÉTAPES","PLAN IN LAYERS","PLANIFICA POR CAPAS","IN ETAPPEN PLANEN","PIANIFICA A LIVELLI"}},
 
 // Campaign names and objectives
 Entry{"FIRST THREAD",{"الخيط الأول","PREMIER FIL","FIRST THREAD","PRIMER HILO","ERSTER FADEN","PRIMO FILO"}},
 Entry{"Record an Echo on the pressure plate. Cross the gate while it stays held.",{"سجّل صدى على لوحة الضغط. اعبر البوابة ما دامت مضغوطة.","Enregistrez un Écho sur la plaque de pression. Franchissez la porte tant qu’elle reste activée.","Record an Echo on the pressure plate. Cross the gate while it stays held.","Graba un Eco en la placa de presión. Cruza la puerta mientras permanezca activada.","Zeichne ein Echo auf der Druckplatte auf. Überquere das Tor, solange es aktiviert bleibt.","Registra un Eco sulla piastra a pressione. Attraversa il varco finché resta attivato."}},
 Entry{"A completed Echo stays in place. Use that persistence to cross the barrier.",{"يبقى الصدى المكتمل في مكانه. استغل ثباته لعبور الحاجز.","Un Écho terminé reste en place. Profitez de sa présence pour franchir l’obstacle.","A completed Echo stays in place. Use that persistence to cross the barrier.","Un Eco completado permanece en su sitio. Aprovecha su permanencia para cruzar la barrera.","Ein abgeschlossenes Echo bleibt stehen. Nutze es, um die Barriere zu passieren.","Un Eco completato resta fermo. Sfrutta la sua permanenza per superare la barriera."}},
 Entry{"DUAL SIGNAL",{"إشارة مزدوجة","DOUBLE SIGNAL","DUAL SIGNAL","SEÑAL DOBLE","DOPPELSIGNAL","DOPPIO SEGNALE"}},
 Entry{"Hold the first gate with an Echo, then switch on the second gate.",{"أبقِ البوابة الأولى مفتوحة بصدى، ثم فعّل مفتاح البوابة الثانية.","Maintenez la première porte avec un Écho, puis activez l’interrupteur de la seconde.","Hold the first gate with an Echo, then switch on the second gate.","Mantén abierta la primera puerta con un Eco y activa después el interruptor de la segunda.","Halte das erste Tor mit einem Echo offen und betätige dann den Schalter des zweiten Tors.","Tieni aperto il primo varco con un Eco, poi attiva l’interruttore del secondo."}},
 Entry{"The plate opens the first route. Look for a second mechanism beyond it.",{"تفتح اللوحة الطريق الأول. ابحث عن آلية ثانية بعده.","La plaque ouvre le premier passage. Cherchez un second mécanisme au-delà.","The plate opens the first route. Look for a second mechanism beyond it.","La placa abre la primera ruta. Busca un segundo mecanismo al otro lado.","Die Platte öffnet den ersten Weg. Suche dahinter nach einem zweiten Mechanismus.","La piastra apre il primo passaggio. Cerca un secondo meccanismo oltre il varco."}},
 Entry{"CONVERGENCE",{"التلاقي","CONVERGENCE","CONVERGENCE","CONVERGENCIA","KONVERGENZ","CONVERGENZA"}},
 Entry{"Hold two gates with separate Echoes, activate the final switch, and reach the exit.",{"أبقِ بوابتين مفتوحتين بصديين منفصلين، ثم فعّل المفتاح الأخير واصل إلى المخرج.","Maintenez deux portes avec des Échos distincts, activez le dernier interrupteur et rejoignez la sortie.","Hold two gates with separate Echoes, activate the final switch, and reach the exit.","Mantén dos puertas abiertas con Ecos distintos, activa el interruptor final y llega a la salida.","Halte zwei Tore mit getrennten Echos offen, aktiviere den letzten Schalter und erreiche den Ausgang.","Tieni aperti due varchi con Eco separati, attiva l’ultimo interruttore e raggiungi l’uscita."}},
 Entry{"Each plate controls a different crossing. The final switch is beyond both plate gates.",{"تتحكم كل لوحة في معبر مختلف. يقع المفتاح الأخير بعد بوابتي اللوحتين.","Chaque plaque contrôle un passage différent. Le dernier interrupteur se trouve après les deux portes.","Each plate controls a different crossing. The final switch is beyond both plate gates.","Cada placa controla un cruce distinto. El interruptor final está más allá de ambas puertas.","Jede Platte steuert einen anderen Übergang. Der letzte Schalter liegt hinter beiden Plattentoren.","Ogni piastra controlla un passaggio diverso. L’ultimo interruttore si trova oltre entrambi i varchi."}},
 Entry{"RELAY",{"التتابع","RELAIS","RELAY","RELEVO","RELAIS","RELAY"}},
 Entry{"Stage two Echoes on separate plates. Cross the horizontal and vertical gates.",{"ضع صديين على لوحتين منفصلتين. اعبر البوابتين الأفقية والعمودية.","Placez deux Échos sur des plaques distinctes. Franchissez les portes horizontale et verticale.","Stage two Echoes on separate plates. Cross the horizontal and vertical gates.","Coloca dos Ecos en placas separadas. Cruza las puertas horizontal y vertical.","Platziere zwei Echos auf getrennten Platten. Überquere das horizontale und das vertikale Tor.","Posiziona due Eco su piastre separate. Attraversa i varchi orizzontale e verticale."}},
 Entry{"The two plates are on different sides of the route. Stage one Echo at each before crossing.",{"تقع اللوحتان على جانبي المسار. ضع صدى على كل واحدة قبل العبور.","Les deux plaques se trouvent de part et d’autre du parcours. Placez un Écho sur chacune avant de traverser.","The two plates are on different sides of the route. Stage one Echo at each before crossing.","Las dos placas están en lados distintos de la ruta. Coloca un Eco en cada una antes de cruzar.","Die beiden Platten liegen auf verschiedenen Seiten des Weges. Platziere vor dem Überqueren je ein Echo darauf.","Le due piastre sono su lati diversi del percorso. Posiziona un Eco su ciascuna prima di attraversare."}},
 Entry{"CROSSFADE",{"تداخل","FONDU CROISÉ","CROSSFADE","FUNDIDO","ÜBERBLENDUNG","DISSOLVENZA INCROCIATA"}},
 Entry{"Hold the first gate with an Echo, then reach the switch in the middle corridor.",{"أبقِ البوابة الأولى مفتوحة بصدى، ثم أصل إلى المفتاح في الممر الأوسط.","Maintenez la première porte avec un Écho, puis atteignez l’interrupteur du couloir central.","Hold the first gate with an Echo, then reach the switch in the middle corridor.","Mantén abierta la primera puerta con un Eco y llega después al interruptor del corredor central.","Halte das erste Tor mit einem Echo offen und erreiche dann den Schalter im mittleren Gang.","Tieni aperto il primo varco con un Eco, poi raggiungi l’interruttore nel corridoio centrale."}},
 Entry{"The switch is in the middle corridor. First create a safe way through the opening barrier.",{"يوجد المفتاح في الممر الأوسط. أنشئ أولًا طريقًا آمنًا عبر الحاجز الأول.","L’interrupteur se trouve dans le couloir central. Ouvrez d’abord un passage sûr dans la première barrière.","The switch is in the middle corridor. First create a safe way through the opening barrier.","El interruptor está en el corredor central. Primero crea un paso seguro a través de la barrera inicial.","Der Schalter befindet sich im mittleren Gang. Schaffe zuerst einen sicheren Weg durch die erste Barriere.","L’interruttore è nel corridoio centrale. Prima crea un passaggio sicuro attraverso la barriera iniziale."}},
 Entry{"FOURFOLD",{"رباعي","QUADRUPLE","FOURFOLD","CUÁDRUPLE","VIERFACH","QUADRUPLO"}},
 Entry{"Hold three gates; the center plate needs an Echo. Then activate the final switch.",{"أبقِ ثلاث بوابات مفتوحة؛ تحتاج اللوحة الوسطى إلى صدى. ثم فعّل المفتاح الأخير.","Maintenez trois portes ouvertes ; la plaque centrale nécessite un Écho. Activez ensuite l’interrupteur final.","Hold three gates; the center plate needs an Echo. Then activate the final switch.","Mantén abiertas tres puertas; la placa central necesita un Eco. Después activa el interruptor final.","Halte drei Tore offen; die mittlere Platte benötigt ein Echo. Aktiviere danach den letzten Schalter.","Tieni aperti tre varchi; la piastra centrale richiede un Eco. Poi attiva l’interruttore finale."}},
 Entry{"The player cannot hold the center plate. Record an Echo there.",{"لا يستطيع اللاعب إبقاء اللوحة الوسطى مضغوطة. سجّل صدى عليها.","Le joueur ne peut pas maintenir la plaque centrale. Enregistrez-y un Écho.","The player cannot hold the center plate. Record an Echo there.","El jugador no puede mantener pulsada la placa central. Graba allí un Eco.","Der Spieler kann die mittlere Platte nicht halten. Zeichne dort ein Echo auf.","Il giocatore non può mantenere premuta la piastra centrale. Registra lì un Eco."}},
 Entry{"AFTERIMAGE",{"أثر لاحق","IMAGE RÉMANENTE","AFTERIMAGE","POSIMAGEN","NACHBILD","IMMAGINE RESIDUA"}},
 Entry{"Keep two Echo-only gates open, then operate the final switch from the lower corridor.",{"أبقِ بوابتين لا يفتحهما إلا الصدى مفتوحتين، ثم شغّل المفتاح الأخير من الممر السفلي.","Maintenez ouvertes deux portes réservées aux Échos, puis actionnez l’interrupteur final depuis le couloir inférieur.","Keep two Echo-only gates open, then operate the final switch from the lower corridor.","Mantén abiertas dos puertas exclusivas para Ecos y acciona el interruptor final desde el corredor inferior.","Halte zwei nur für Echos zugängliche Tore offen und betätige den letzten Schalter vom unteren Gang aus.","Tieni aperti due varchi riservati agli Eco, poi aziona l’interruttore finale dal corridoio inferiore."}},
 Entry{"Two Echoes must hold different plates at once. Their routes are short; the exit route is not.",{"يجب أن يضغط صديان لوحتين مختلفتين في الوقت نفسه. مساراتهما قصيرة، لكن طريق الخروج ليس كذلك.","Deux Échos doivent maintenir deux plaques différentes simultanément. Leurs parcours sont courts, contrairement au chemin vers la sortie.","Two Echoes must hold different plates at once. Their routes are short; the exit route is not.","Dos Ecos deben mantener placas distintas al mismo tiempo. Sus rutas son cortas; la ruta de salida no lo es.","Zwei Echos müssen gleichzeitig verschiedene Platten halten. Ihre Wege sind kurz, der Weg zum Ausgang nicht.","Due Eco devono tenere premute piastre diverse contemporaneamente. I loro percorsi sono brevi; quello verso l’uscita no."}},
 Entry{"SECOND VOICE",{"الصوت الثاني","SECONDE VOIX","SECOND VOICE","SEGUNDA VOZ","ZWEITE STIMME","SECONDA VOCE"}},
 Entry{"Record an Echo to operate the first switch. Reach and operate the second switch yourself.",{"سجّل صدى لتشغيل المفتاح الأول. ثم أصل بنفسك إلى المفتاح الثاني وشغّله.","Enregistrez un Écho pour actionner le premier interrupteur. Atteignez et actionnez vous-même le second.","Record an Echo to operate the first switch. Reach and operate the second switch yourself.","Graba un Eco para accionar el primer interruptor. Llega y activa tú mismo el segundo.","Zeichne ein Echo auf, um den ersten Schalter zu betätigen. Erreiche und betätige den zweiten selbst.","Registra un Eco per azionare il primo interruttore. Raggiungi e aziona tu stesso il secondo."}},
 Entry{"Echoes can interact. End beside the first switch, then record Interact.",{"تستطيع الأصداء التفاعل. أنهِ التسجيل بجانب المفتاح الأول، ثم سجّل التفاعل.","Les Échos peuvent interagir. Terminez près du premier interrupteur, puis enregistrez l’interaction.","Echoes can interact. End beside the first switch, then record Interact.","Los Ecos pueden interactuar. Termina junto al primer interruptor y graba la interacción.","Echos können interagieren. Beende die Aufnahme neben dem ersten Schalter und zeichne die Interaktion auf.","Gli Eco possono interagire. Termina accanto al primo interruttore, poi registra l’interazione."}},
 Entry{"RESONANCE",{"الرنين","RÉSONANCE","RESONANCE","RESONANCIA","RESONANZ","RISONANZA"}},
 Entry{"Hold the first gate with an Echo, let a second Echo activate the relay, then open the final gate yourself.",{"أبقِ البوابة الأولى مفتوحة بصدى، واجعل صدى ثانيًا يفعّل المرحّل، ثم افتح البوابة الأخيرة بنفسك.","Maintenez la première porte avec un Écho, faites activer le relais par un second, puis ouvrez vous-même la dernière porte.","Hold the first gate with an Echo, let a second Echo activate the relay, then open the final gate yourself.","Mantén abierta la primera puerta con un Eco, deja que un segundo active el relé y abre tú la puerta final.","Halte das erste Tor mit einem Echo offen, lass ein zweites Echo das Relais aktivieren und öffne das letzte Tor selbst.","Tieni aperto il primo varco con un Eco, fai attivare il relè a un secondo Eco e apri tu l’ultimo varco."}},
 Entry{"The first Echo only needs to reach the plate. The second must pass through that gate before interacting north of its final tile.",{"يكفي أن يصل الصدى الأول إلى اللوحة. يجب أن يعبر الثاني تلك البوابة قبل التفاعل شمال مربعه الأخير.","Le premier Écho doit seulement atteindre la plaque. Le second doit franchir cette porte avant d’interagir au nord de sa case finale.","The first Echo only needs to reach the plate. The second must pass through that gate before interacting north of its final tile.","El primer Eco solo debe llegar a la placa. El segundo debe cruzar esa puerta antes de interactuar al norte de su casilla final.","Das erste Echo muss nur die Platte erreichen. Das zweite muss durch dieses Tor gehen, bevor es nördlich seines Zielfelds interagiert.","Il primo Eco deve solo raggiungere la piastra. Il secondo deve attraversare quel varco prima di interagire a nord della sua casella finale."}},
 Entry{"CONTRAPASS",{"الممر المعاكس","CONTRE-PASSAGE","CONTRAPASS","CONTRAPASO","GEGENPASSAGE","CONTROPASSAGGIO"}},
 Entry{"Echo one unlocks the first crossing. Echo two holds the next gate. You open the final route.",{"يفتح الصدى الأول المعبر الأول. ويحافظ الثاني على البوابة التالية. أنت تفتح الطريق الأخير.","Le premier Écho déverrouille le premier passage. Le second maintient la porte suivante. Vous ouvrez le dernier chemin.","Echo one unlocks the first crossing. Echo two holds the next gate. You open the final route.","El primer Eco desbloquea el primer cruce. El segundo mantiene abierta la siguiente puerta. Tú abres la ruta final.","Echo eins öffnet den ersten Übergang. Echo zwei hält das nächste Tor offen. Du öffnest den letzten Weg.","Il primo Eco sblocca il primo passaggio. Il secondo tiene aperto il varco successivo. Tu apri il percorso finale."}},
 Entry{"Record the first Echo beside the switch and interact east. Then record the second Echo through the open gate to the plate.",{"سجّل الصدى الأول بجانب المفتاح وتفاعل شرقًا. ثم سجّل الصدى الثاني عبر البوابة المفتوحة حتى اللوحة.","Enregistrez le premier Écho près de l’interrupteur et interagissez vers l’est. Enregistrez ensuite le second à travers la porte ouverte jusqu’à la plaque.","Record the first Echo beside the switch and interact east. Then record the second Echo through the open gate to the plate.","Graba el primer Eco junto al interruptor e interactúa hacia el este. Después graba el segundo Eco a través de la puerta abierta hasta la placa.","Zeichne das erste Echo neben dem Schalter auf und interagiere nach Osten. Zeichne dann das zweite Echo durch das offene Tor bis zur Platte auf.","Registra il primo Eco accanto all’interruttore e interagisci verso est. Poi registra il secondo Eco attraverso il varco aperto fino alla piastra."}},
 Entry{"PARALLAX",{"اختلاف المنظر","PARALLAXE","PARALLAX","PARALAJE","PARALLAXE","PARALLASSE"}},
 Entry{"Keep the first crossing held, stage an Echo-only relay beyond it, then open the final route yourself.",{"أبقِ المعبر الأول مفتوحًا، وضع صدى على المرحّل المخصص للأصداء بعده، ثم افتح الطريق الأخير بنفسك.","Maintenez le premier passage ouvert, placez un Écho sur le relais réservé aux Échos au-delà, puis ouvrez vous-même le dernier chemin.","Keep the first crossing held, stage an Echo-only relay beyond it, then open the final route yourself.","Mantén abierto el primer cruce, coloca un Eco en el relé exclusivo para Ecos más allá y abre tú la ruta final.","Halte den ersten Übergang offen, platziere dahinter ein Echo auf dem Echo-Relais und öffne den letzten Weg selbst.","Tieni aperto il primo passaggio, posiziona un Eco sul relè riservato agli Eco oltre il varco e apri tu il percorso finale."}},
 Entry{"The second relay cannot be held by the player. The first Echo opens the way for a longer recording.",{"لا يستطيع اللاعب الضغط على المرحّل الثاني. يفتح الصدى الأول الطريق لتسجيل أطول.","Le joueur ne peut pas maintenir le second relais. Le premier Écho ouvre la voie à un enregistrement plus long.","The second relay cannot be held by the player. The first Echo opens the way for a longer recording.","El jugador no puede mantener pulsado el segundo relé. El primer Eco abre el camino para una grabación más larga.","Der Spieler kann das zweite Relais nicht halten. Das erste Echo öffnet den Weg für eine längere Aufnahme.","Il giocatore non può tenere premuto il secondo relè. Il primo Eco apre la strada a una registrazione più lunga."}},
 Entry{"LAST THREAD",{"الخيط الأخير","DERNIER FIL","LAST THREAD","ÚLTIMO HILO","LETZTER FADEN","ULTIMO FILO"}},
 Entry{"One Echo opens the first gate, another holds the relay beyond it. Open the final gate yourself.",{"يفتح صدى واحد البوابة الأولى، ويحافظ صدى آخر على المرحّل بعدها. افتح البوابة الأخيرة بنفسك.","Un Écho ouvre la première porte, un autre maintient le relais au-delà. Ouvrez vous-même la dernière porte.","One Echo opens the first gate, another holds the relay beyond it. Open the final gate yourself.","Un Eco abre la primera puerta y otro mantiene el relé más allá. Abre tú la puerta final.","Ein Echo öffnet das erste Tor, ein anderes hält das Relais dahinter. Öffne das letzte Tor selbst.","Un Eco apre il primo varco, un altro mantiene il relè oltre di esso. Apri tu il varco finale."}},
 Entry{"The first Echo must interact, not just stand. The second cannot cross until the first switch is held.",{"يجب أن يتفاعل الصدى الأول، لا أن يقف فقط. لا يستطيع الثاني العبور حتى يبقى المفتاح الأول مفعّلًا.","Le premier Écho doit interagir, pas seulement rester immobile. Le second ne peut passer tant que le premier interrupteur n’est pas activé.","The first Echo must interact, not just stand. The second cannot cross until the first switch is held.","El primer Eco debe interactuar, no solo quedarse quieto. El segundo no puede cruzar hasta que el primer interruptor esté activado.","Das erste Echo muss interagieren und darf nicht nur stehen bleiben. Das zweite kann erst passieren, wenn der erste Schalter aktiviert ist.","Il primo Eco deve interagire, non solo restare fermo. Il secondo non può attraversare finché il primo interruttore non è attivo."}},
 // Tutorial copy
 Entry{"ECHOES REMAIN",{"تبقى الأصداء","LES ÉCHOS RESTENT","ECHOES REMAIN","LOS ECOS PERMANECEN","ECHOS BLEIBEN","GLI ECHI RESTANO"}},
 Entry{"Find the glowing exit tile. Walls block your movement, doors block closed routes, and each level has a puzzle objective.",{"اعثر على مربع الخروج المتوهج. تمنع الجدران حركتك، وتغلق الأبواب المسارات، ولكل مرحلة هدف لغز.","Trouvez la case de sortie lumineuse. Les murs bloquent vos déplacements, les portes fermées barrent les passages et chaque niveau propose un objectif.","Find the glowing exit tile. Walls block your movement, doors block closed routes, and each level has a puzzle objective.","Encuentra la casilla de salida iluminada. Los muros bloquean tu movimiento, las puertas cerradas bloquean rutas y cada nivel tiene un objetivo.","Finde das leuchtende Ausgangsfeld. Wände blockieren deine Bewegung, geschlossene Türen versperren Wege und jedes Level hat ein Rätselziel.","Trova la casella d’uscita luminosa. I muri bloccano il movimento, le porte chiuse sbarrano i percorsi e ogni livello ha un obiettivo."}},
 Entry{"Press R to start recording. Move or interact, then press R again to finish. The Echo replays that sequence from its starting tile.",{"اضغط \u2066R\u2069 لبدء التسجيل. تحرّك أو تفاعل، ثم اضغط \u2066R\u2069 مجددًا للإنهاء. يعيد الصدى تنفيذ التسلسل من مربع البداية.","Appuyez sur R pour enregistrer. Déplacez-vous ou interagissez, puis appuyez de nouveau sur R pour terminer. L’Écho rejoue la séquence depuis sa case de départ.","Press R to start recording. Move or interact, then press R again to finish. The Echo replays that sequence from its starting tile.","Pulsa R para empezar a grabar. Muévete o interactúa y pulsa R otra vez para terminar. El Eco repite la secuencia desde su casilla inicial.","Drücke R zum Aufzeichnen. Bewege dich oder interagiere und drücke erneut R zum Beenden. Das Echo spielt die Folge vom Startfeld aus ab.","Premi R per iniziare la registrazione. Muoviti o interagisci, poi premi di nuovo R per terminare. L’Eco ripete la sequenza dalla casella iniziale."}},
 Entry{"A finished Echo stays where its recording ends. Use it to hold a pressure plate or Echo-only plate while you take another route.",{"يبقى الصدى المكتمل في مكان انتهاء تسجيله. استخدمه للضغط على لوحة ضغط أو لوحة خاصة بالأصداء بينما تسلك طريقًا آخر.","Un Écho terminé reste là où son enregistrement s’achève. Utilisez-le pour maintenir une plaque de pression ou une plaque réservée aux Échos pendant que vous empruntez un autre chemin.","A finished Echo stays where its recording ends. Use it to hold a pressure plate or Echo-only plate while you take another route.","Un Eco terminado permanece donde acaba su grabación. Úsalo para mantener una placa de presión o una placa exclusiva para Ecos mientras tomas otra ruta.","Ein abgeschlossenes Echo bleibt am Ende seiner Aufnahme stehen. Nutze es, um eine Druckplatte oder Echo-Platte zu halten, während du einen anderen Weg nimmst.","Un Eco terminato resta dove finisce la registrazione. Usalo per tenere premuta una piastra a pressione o riservata agli Eco mentre percorri un’altra strada."}},
 Entry{"Stand next to a switch and press E, SPACE, or F. Echoes can interact too. Active mechanisms open their linked doors.",{"قف بجانب المفتاح واضغط \u2066E\u2069 أو \u2066SPACE\u2069 أو \u2066F\u2069. تستطيع الأصداء التفاعل أيضًا. تفتح الآليات النشطة الأبواب المرتبطة بها.","Placez-vous près d’un interrupteur et appuyez sur E, ESPACE ou F. Les Échos peuvent aussi interagir. Les mécanismes actifs ouvrent les portes qui leur sont liées.","Stand next to a switch and press E, SPACE, or F. Echoes can interact too. Active mechanisms open their linked doors.","Ponte junto a un interruptor y pulsa E, ESPACIO o F. Los Ecos también pueden interactuar. Los mecanismos activos abren sus puertas vinculadas.","Stelle dich neben einen Schalter und drücke E, LEERTASTE oder F. Auch Echos können interagieren. Aktive Mechanismen öffnen ihre verbundenen Türen.","Mettiti accanto a un interruttore e premi E, SPAZIO o F. Anche gli Eco possono interagire. I meccanismi attivi aprono le porte collegate."}},
 Entry{"Build short recordings first, then add another track and move yourself. Up to four Echo tracks can cooperate. X restarts the level.",{"أنشئ تسجيلات قصيرة أولًا، ثم أضف مسارًا آخر وتحرك بنفسك. يمكن أن تتعاون أربعة مسارات صدى كحد أقصى. يعيد X المرحلة.","Créez d’abord de courts enregistrements, puis ajoutez une piste et déplacez-vous. Jusqu’à quatre Échos peuvent coopérer. X recommence le niveau.","Build short recordings first, then add another track and move yourself. Up to four Echo tracks can cooperate. X restarts the level.","Crea primero grabaciones cortas, luego añade otra pista y muévete tú. Pueden cooperar hasta cuatro Ecos. X reinicia el nivel.","Erstelle zuerst kurze Aufnahmen, füge dann eine weitere Spur hinzu und bewege dich selbst. Bis zu vier Echo-Spuren können zusammenarbeiten. X startet das Level neu.","Crea prima registrazioni brevi, poi aggiungi un’altra traccia e muoviti tu. Possono collaborare fino a quattro Eco. X riavvia il livello."}},
 Entry{"CHAPTER",{"الفصل","CHAPITRE","CHAPTER","CAPÍTULO","KAPITEL","CAPITOLO"}},
 Entry{"PAGE",{"الصفحة","PAGE","PAGE","PÁGINA","SEITE","PAGINA"}},
 Entry{"NEXT",{"التالي","SUIVANT","NEXT","SIGUIENTE","WEITER","AVANTI"}},
 Entry{"PLAY",{"تشغيل","LECTURE","PLAY","REPRODUCIR","ABSPIELEN","RIPRODUCI"}},
 Entry{"HOLD",{"ثابت","MAINTENU","HOLD","MANTENER","GEHALTEN","MANTIENI"}},
 Entry{"STOP",{"إيقاف","ARRÊT","STOP","DETENER","STOPP","STOP"}},
 Entry{"REC ON",{"تسجيل","ENREG.","REC ON","GRABANDO","AUFNAHME","REGISTRA"}},
 Entry{"REC OFF",{"غير مسجل","À L’ARRÊT","REC OFF","DETENIDO","INAKTIV","FERMO"}},
 Entry{"IDLE",{"خامل","INACTIF","IDLE","INACTIVO","INAKTIV","INATTIVO"}},
 Entry{"DESKTOP",{"سطح المكتب","BUREAU","DESKTOP","ESCRITORIO","DESKTOP","DESKTOP"}},
 Entry{"ACTIONS",{"الحركات","ACTIONS","ACTIONS","ACCIONES","AKTIONEN","AZIONI"}},
 Entry{"ATTEMPT",{"المحاولة","TENTATIVE","ATTEMPT","INTENTO","VERSUCH","TENTATIVO"}},
 Entry{"TICK",{"النبضة","TOUR","TICK","TURNO","TAKT","TICK"}},

 Entry{"A GAME ABOUT COOPERATING WITH YOUR PAST",{"لعبة عن التعاون مع ماضيك","UN JEU OÙ VOUS COOPÉREZ AVEC VOTRE PASSÉ","A GAME ABOUT COOPERATING WITH YOUR PAST","UN JUEGO SOBRE COOPERAR CON TU PASADO","EIN SPIEL ÜBER DIE ZUSAMMENARBEIT MIT DEINER VERGANGENHEIT","UN GIOCO IN CUI COLLABORI CON IL TUO PASSATO"}},
 Entry{"A PUZZLE OF TIME, MEMORY AND MOTION",{"لغز من الزمن والذاكرة والحركة","UN PUZZLE DE TEMPS, DE MÉMOIRE ET DE MOUVEMENT","A PUZZLE OF TIME, MEMORY AND MOTION","UN PUZLE DE TIEMPO, MEMORIA Y MOVIMIENTO","EIN RÄTSEL AUS ZEIT, ERINNERUNG UND BEWEGUNG","UN ENIGMA DI TEMPO, MEMORIA E MOVIMENTO"}},
 Entry{"DESIGNED AND BUILT BY HK LABS",{"تصميم وتطوير HK LABS","CONÇU ET DÉVELOPPÉ PAR HK LABS","DESIGNED AND BUILT BY HK LABS","DISEÑADO Y DESARROLLADO POR HK LABS","ENTWORFEN UND ENTWICKELT VON HK LABS","IDEATO E SVILUPPATO DA HK LABS"}},
 Entry{"RECORD A PATH. LET IT BECOME YOUR PARTNER.",{"سجّل مسارًا واجعله شريكك.","ENREGISTREZ UN PARCOURS. FAITES-EN VOTRE PARTENAIRE.","RECORD A PATH. LET IT BECOME YOUR PARTNER.","GRABA UNA RUTA. CONVIÉRTELA EN TU ALIADA.","ZEICHNE EINEN PFAD AUF. MACH IHN ZU DEINEM PARTNER.","REGISTRA UN PERCORSO. FALLO DIVENTARE IL TUO ALLEATO."}},
 Entry{"SDL3  |  C++20  |  ORIGINAL PROCEDURAL VISUALS",{"SDL3  |  C++20  |  مرئيات إجرائية أصلية","SDL3  |  C++20  |  VISUELS PROCÉDURAUX ORIGINAUX","SDL3  |  C++20  |  ORIGINAL PROCEDURAL VISUALS","SDL3  |  C++20  |  VISUALES PROCEDIMENTALES ORIGINALES","SDL3  |  C++20  |  ORIGINALE PROZEDURALE VISUALISIERUNG","SDL3  |  C++20  |  GRAFICA PROCEDURALE ORIGINALE"}},
 Entry{"TLE DETERMINISTIC SIMULATION",{"محاكاة حتمية TLE","SIMULATION DÉTERMINISTE TLE","TLE DETERMINISTIC SIMULATION","SIMULACIÓN DETERMINISTA TLE","DETERMINISTISCHE TLE-SIMULATION","SIMULAZIONE DETERMINISTICA TLE"}},
 Entry{"ECHOES SYNCHRONIZED",{"تمت مزامنة الأصداء","ÉCHOS SYNCHRONISÉS","ECHOES SYNCHRONIZED","ECOS SINCRONIZADOS","ECHOS SYNCHRONISIERT","ECHI SINCRONIZZATI"}},
 Entry{"CAMPAIGN COMPLETE",{"اكتملت الحملة","CAMPAGNE TERMINÉE","CAMPAIGN COMPLETE","CAMPAÑA COMPLETADA","KAMPAGNE ABGESCHLOSSEN","CAMPAGNA COMPLETATA"}},
 Entry{"NO TRACK RECORDED",{"لم يتم تسجيل أي مسار","AUCUNE PISTE ENREGISTRÉE","NO TRACK RECORDED","NO SE HA GRABADO NINGUNA RUTA","KEINE SPUR AUFGEZEICHNET","NESSUNA TRACCIA REGISTRATA"}},
 Entry{"TRACK LIMIT REACHED",{"تم بلوغ الحد الأقصى للمسارات","LIMITE DE PISTES ATTEINTE","TRACK LIMIT REACHED","LÍMITE DE PISTAS ALCANZADO","SPUREN-LIMIT ERREICHT","LIMITE TRACCE RAGGIUNTO"}},
 Entry{"RECORDER FAILED",{"فشل المسجّل","ÉCHEC DE L’ENREGISTREUR","RECORDER FAILED","ERROR DEL GRABADOR","AUFZEICHNUNG FEHLGESCHLAGEN","REGISTRATORE NON RIUSCITO"}},
 Entry{"RECORDING ERROR",{"خطأ في التسجيل","ERREUR D’ENREGISTREMENT","RECORDING ERROR","ERROR DE GRABACIÓN","AUFZEICHNUNGSFEHLER","ERRORE DI REGISTRAZIONE"}},
 Entry{"EMPTY OR INVALID TRACK",{"مسار فارغ أو غير صالح","PISTE VIDE OU INVALIDE","EMPTY OR INVALID TRACK","PISTA VACÍA O NO VÁLIDA","LEERE ODER UNGÜLTIGE SPUR","TRACCIA VUOTA O NON VALIDA"}},
 Entry{"ECHO ERROR",{"خطأ في الصدى","ERREUR D’ÉCHO","ECHO ERROR","ERROR DE ECO","ECHO-FEHLER","ERRORE ECO"}},
 Entry{"SIMULATION ERROR",{"خطأ في المحاكاة","ERREUR DE SIMULATION","SIMULATION ERROR","ERROR DE SIMULACIÓN","SIMULATIONSFEHLER","ERRORE DI SIMULAZIONE"}},
 Entry{"ONE ACTION PER TICK",{"إجراء واحد لكل نبضة","UNE ACTION PAR TICK","ONE ACTION PER TICK","UNA ACCIÓN POR TICK","EINE AKTION PRO TICK","UNA AZIONE PER TICK"}},
 Entry{"FINISH RECORDING BEFORE SAVE",{"أنه التسجيل قبل الحفظ","TERMINEZ L’ENREGISTREMENT AVANT DE SAUVEGARDER","FINISH RECORDING BEFORE SAVE","TERMINA LA GRABACIÓN ANTES DE GUARDAR","BEENDE DIE AUFZEICHNUNG VOR DEM SPEICHERN","TERMINA LA REGISTRAZIONE PRIMA DI SALVARE"}},
 Entry{"SAVE UNAVAILABLE",{"الحفظ غير متاح","SAUVEGARDE INDISPONIBLE","SAVE UNAVAILABLE","GUARDADO NO DISPONIBLE","SPEICHERN NICHT VERFÜGBAR","SALVATAGGIO NON DISPONIBILE"}},
 Entry{"LOAD UNAVAILABLE",{"التحميل غير متاح","CHARGEMENT INDISPONIBLE","LOAD UNAVAILABLE","CARGA NO DISPONIBLE","LADEN NICHT VERFÜGBAR","CARICAMENTO NON DISPONIBILE"}},
 Entry{"NO VALID SAVE",{"لا توجد محفوظات صالحة","AUCUNE SAUVEGARDE VALIDE","NO VALID SAVE","NO HAY UNA PARTIDA VÁLIDA","KEIN GÜLTIGER SPIELSTAND","NESSUN SALVATAGGIO VALIDO"}},
 Entry{"SAVE RESTORED",{"تمت استعادة الحفظ","SAUVEGARDE RESTAURÉE","SAVE RESTORED","PARTIDA RESTAURADA","SPIELSTAND WIEDERHERGESTELLT","SALVATAGGIO RIPRISTINATO"}},
 Entry{"PLATES",{"الألواح","PLAQUES","PLATES","PLACAS","PLATTEN","PIASTRE"}},
 Entry{"ECHO PLATES",{"ألواح الصدى","PLAQUES D’ÉCHO","ECHO PLATES","PLACAS DE ECO","ECHO-PLATTEN","PIASTRE ECO"}},
 Entry{"DOORS",{"الأبواب","PORTES","DOORS","PUERTAS","TORE","PORTE"}},
 Entry{"SWITCHES",{"المفاتيح","INTERRUPTEURS","SWITCHES","INTERRUPTORES","SCHALTER","INTERRUTTORI"}},
 Entry{"LEFT",{"يسار","GAUCHE","LEFT","IZQUIERDA","LINKS","SINISTRA"}},
 Entry{"RIGHT",{"يمين","DROITE","RIGHT","DERECHA","RECHTS","DESTRA"}},
 Entry{"UP",{"أعلى","HAUT","UP","ARRIBA","OBEN","SU"}},
 Entry{"DOWN",{"أسفل","BAS","DOWN","ABAJO","UNTEN","GIÙ"}},
 Entry{"INTERACT",{"تفاعل","INTERAGIR","INTERACT","INTERACTUAR","INTERAGIEREN","INTERAGISCI"}},
 Entry{"RECORD",{"تسجيل","ENREGISTRER","RECORD","GRABAR","AUFNEHMEN","REGISTRA"}},
 Entry{"PAUSE",{"إيقاف مؤقت","PAUSE","PAUSE","PAUSA","PAUSE","PAUSA"}},
 Entry{"MENU",{"القائمة","MENU","MENU","MENÚ","MENÜ","MENU"}},
 Entry{"PREV",{"السابق","PRÉCÉDENT","PREV","ANTERIOR","ZURÜCK","PRECEDENTE"}},
 Entry{"FINISH",{"إنهاء","TERMINER","FINISH","FINALIZAR","ABSCHLIESSEN","FINE"}},
 Entry{"PLAY",{"تشغيل","LECTURE","PLAY","REPRODUCIR","ABSPIELEN","RIPRODUCI"}},
 Entry{"HOLD",{"ثابت","IMMOBILE","HOLD","FIJO","HALTEN","FERMO"}},
 Entry{"STOP",{"إيقاف","ARRÊT","STOP","DETENER","STOPP","STOP"}},
 Entry{"REC ON",{"التسجيل يعمل","ENREGISTREMENT ACTIF","REC ON","GRABACIÓN ACTIVA","AUFNAHME AN","REGISTRAZIONE ATTIVA"}},
 Entry{"REC OFF",{"التسجيل متوقف","ENREGISTREMENT ARRÊTÉ","REC OFF","GRABACIÓN INACTIVA","AUFNAHME AUS","REGISTRAZIONE FERMA"}},
 Entry{"RESTART THIS LEVEL?",{"إعادة هذه المرحلة؟","RECOMMENCER CE NIVEAU ?","RESTART THIS LEVEL?","¿REINICIAR ESTE NIVEL?","DIESES LEVEL NEU STARTEN?","RIAVVIARE QUESTO LIVELLO?"}},
 Entry{"LOAD SAVED GAME?",{"تحميل اللعبة المحفوظة؟","CHARGER LA PARTIE SAUVEGARDÉE ?","LOAD SAVED GAME?","¿CARGAR LA PARTIDA GUARDADA?","GESPEICHERTES SPIEL LADEN?","CARICARE LA PARTITA SALVATA? "}},
 Entry{"RETURN TO MAIN MENU?",{"العودة إلى القائمة الرئيسية؟","RETOURNER AU MENU PRINCIPAL ?","RETURN TO MAIN MENU?","¿VOLVER AL MENÚ PRINCIPAL?","ZUM HAUPTMENÜ ZURÜCKKEHREN?","TORNARE AL MENU PRINCIPALE? "}},
 Entry{"PRESS ESC TO RETURN",{"اضغط ESC للعودة","APPUYEZ SUR ÉCHAP POUR REVENIR","PRESS ESC TO RETURN","PULSA ESC PARA VOLVER","ESC ZUM ZURÜCKKEHREN","PREMI ESC PER TORNARE"}},
 Entry{"A GAME ABOUT COOPERATING WITH YOUR PAST",{"لعبة عن التعاون مع ماضيك","UN JEU SUR LA COOPÉRATION AVEC SON PASSÉ","A GAME ABOUT COOPERATING WITH YOUR PAST","UN JUEGO SOBRE COOPERAR CON TU PASADO","EIN SPIEL ÜBER DIE ZUSAMMENARBEIT MIT DEINER VERGANGENHEIT","UN GIOCO SULLA COLLABORAZIONE CON IL PROPRIO PASSATO"}},
 Entry{"DESIGNED AND BUILT BY HK LABS",{"تصميم وتطوير HK LABS","CONÇU ET DÉVELOPPÉ PAR HK LABS","DESIGNED AND BUILT BY HK LABS","DISEÑADO Y DESARROLLADO POR HK LABS","ENTWORFEN UND ENTWICKELT VON HK LABS","IDEATO E SVILUPPATO DA HK LABS"}},
 Entry{"ESC BACK  |  ENTER PLAY",{"ESC رجوع  |  ENTER لعب","ÉCHAP RETOUR  |  ENTRÉE JOUER","ESC BACK  |  ENTER PLAY","ESC VOLVER  |  ENTER JUGAR","ESC ZURÜCK  |  ENTER SPIELEN","ESC INDIETRO  |  INVIO GIOCA"}},
 Entry{"LEFT / RIGHT OR ENTER TO NAVIGATE  |  ESC MENU",{"يسار / يمين أو ENTER للتنقل  |  ESC القائمة","GAUCHE / DROITE OU ENTRÉE POUR NAVIGUER  |  ÉCHAP MENU","LEFT / RIGHT OR ENTER TO NAVIGATE  |  ESC MENU","IZQUIERDA / DERECHA O ENTER PARA NAVEGAR  |  ESC MENÚ","LINKS / RECHTS ODER ENTER ZUM NAVIGIEREN  |  ESC MENÜ","SINISTRA / DESTRA O INVIO PER NAVIGARE  |  ESC MENU"}},
 Entry{"LEFT / RIGHT: CHANGE  |  ENTER: SELECT  |  ESC: BACK",{"يسار / يمين: تغيير  |  ENTER: اختيار  |  ESC: رجوع","GAUCHE / DROITE : MODIFIER  |  ENTRÉE : CHOISIR  |  ÉCHAP : RETOUR","LEFT / RIGHT: CHANGE  |  ENTER: SELECT  |  ESC: BACK","IZQUIERDA / DERECHA: CAMBIAR  |  ENTER: ELEGIR  |  ESC: VOLVER","LINKS / RECHTS: ÄNDERN  |  ENTER: WÄHLEN  |  ESC: ZURÜCK","SINISTRA / DESTRA: MODIFICA  |  INVIO: SELEZIONA  |  ESC: INDIETRO"}},
 Entry{"WASD / ARROWS: MOVE   E: INTERACT   R: RECORD   ESC: PAUSE",{"\u2066WASD\u2069 / الأسهم: حركة   \u2066E\u2069: تفاعل   \u2066R\u2069: تسجيل   \u2066ESC\u2069: إيقاف مؤقت","WASD / FLÈCHES : BOUGER   E : INTERAGIR   R : ENREGISTRER   ÉCHAP : PAUSE","WASD / ARROWS: MOVE   E: INTERACT   R: RECORD   ESC: PAUSE","WASD / FLECHAS: MOVER   E: INTERACTUAR   R: GRABAR   ESC: PAUSA","WASD / PFEILE: BEWEGEN   E: INTERAGIEREN   R: AUFNEHMEN   ESC: PAUSE","WASD / FRECCE: MUOVI   E: INTERAGISCI   R: REGISTRA   ESC: PAUSA"}}
};
}
std::string_view Translate(std::string_view source,Language language) noexcept {
    const auto index=static_cast<std::size_t>(language);
    if(index>=6U)return source;
    for(const auto&entry:kEntries)if(entry.source==source)return entry.translated[index];
    return source;
}
std::string Localize(std::string_view source,Language language) {
    if(const auto exact=Translate(source,language);exact!=source)return std::string(exact);
    constexpr std::array<std::pair<std::string_view,std::string_view>,8> prefixes{{
        {"ACTIONS ","ACTIONS"},{"ATTEMPT ","ATTEMPT"},{"TICK ","TICK"},{"LEVEL ","LEVEL"},
        {"CHAPTER ","CHAPTER"},{"PAGE ","PAGE"},{"NEXT: ","NEXT"},{"ECHO TRACKS: ","ECHO TRACKS"}
    }};
    for(const auto&[prefix,key]:prefixes)if(source.starts_with(prefix)){
        const auto translated=Translate(key,language);
        
        std::string suffix{source.substr(prefix.size())};
        if(prefix=="NEXT: ")suffix=std::string(Translate(suffix,language));
        if(prefix=="LEVEL "){
            const auto separator=suffix.find(' ');
            if(separator!=std::string::npos)
                suffix=suffix.substr(0,separator+1)+std::string(Translate(std::string_view{suffix}.substr(separator+1),language));
        }
        if(prefix=="ACTIONS "){
            constexpr std::string_view marker=" | ATTEMPT ";
            const auto split=suffix.find(marker);
            if(split!=std::string::npos)
                suffix=suffix.substr(0,split)+" | "+std::string(Translate("ATTEMPT",language))+" "+suffix.substr(split+marker.size());
        }
        const std::string separator=(prefix=="NEXT: "||prefix=="ECHO TRACKS: ")?": ":" ";
        return std::string(translated)+separator+suffix;
    }
    return std::string(source);
}
} // namespace traceloom::content
