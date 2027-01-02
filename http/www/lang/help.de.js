// Help content (German). Static, trusted HTML.
//   sections: shown on the help page; elements with id 'h_<topic>' are shown by the '?' buttons

export const sections = [
   {
      id: 'intro', title: 'Allgemein',
      html: `
         <p><b>EPGd</b> ist die Weboberfläche des <b>E</b>lectronic <b>P</b>rogram <b>G</b>uide <b>d</b>aemon für den
         <b>V</b>ideo <b>D</b>isk <b>R</b>ecorder (VDR). Damit kannst du</p>
         <ul>
            <li>das aktuelle TV-Programm und das Programm der nächsten Tage ansehen,</li>
            <li>Timer und Suchtimer anlegen und verwalten,</li>
            <li>die Aufnahmen aller VDRs durchsuchen, abspielen, umbenennen und löschen.</li>
         </ul>
         <h4>Bedienung</h4>
         <ul>
            <li>Die <b>Statusleiste</b> unten zeigt links den Status des <b>epgd</b> (grün: bereit, gelb: beschäftigt, grau: nicht verbunden) und rechts seine Version.</li>
            <li>Oben rechts wählst du den <b>VDR</b>, auf dem umgeschaltet bzw. abgespielt wird.</li>
            <li>Ein Klick auf eine Sendung öffnet die <b>Detailansicht</b> – in der Zeitleiste je nach Einstellung das <b>Infofeld</b>.</li>
            <li>Ein Klick auf das Sender-Logo in der Programm-Ansicht springt ins Magazin zu diesem Sender,
                das <span class="kbd">TV</span>-Symbol daneben schaltet den VDR auf diesen Sender um.</li>
            <li>Jede Seite hat eine eigene Adresse – du kannst sie als Lesezeichen speichern, der Zurück-Knopf des Browsers funktioniert.</li>
            <li>Die Oberfläche passt sich an Handy, Tablet und Desktop an und folgt dem hellen oder dunklen Farbschema des Systems.</li>
         </ul>`
   },
   {
      id: 'overview', title: 'Übersicht',
      html: `
         <p>Der Stand auf einen Blick, wird jede Minute aktualisiert. Die Kacheln oben führen zur jeweiligen Seite.</p>
         <ul>
            <li><b>Kacheln</b> – laufende Aufnahmen, geplante Timer (und wie viele davon in den nächsten 24 Stunden),
                Anzahl und Gesamtlänge der Aufnahmen, freier Platz mit geschätzter Aufnahmezeit, aktive Suchtimer,
                neue Nachrichten und das letzte bzw. nächste EPG-Update des epgd.</li>
            <li><b>Laufende Aufnahmen</b> – mit Fortschritt und Restzeit, nur wenn gerade aufgenommen wird.</li>
            <li><b>Nächste Timer</b> – nach Tagen gruppiert; ein Klick öffnet die Sendung.</li>
            <li><b>Letzte Aufnahmen</b> – die neuesten Aufnahmen, mit Knopf zum Abspielen im Browser.</li>
            <li><b>Hinweise</b> – Timer-Fehler der letzten 7 Tage, Aufträge, die noch auf einen VDR warten,
                knapper Platz (unter 10&nbsp;%) und ungelesene Nachrichten.</li>
            <li><b>VDRs</b> – epgd und bis zu 9 VDRs mit Status (verbundene zuerst, nicht im Web freigegebene sind markiert); ein getrennter VDR mit bekannter
                MAC-Adresse kann per <i>Wecken</i> (Wake on LAN) gestartet werden.</li>
            <li><b>Speicherplatz</b> – je Videoverzeichnis; VDRs mit gemeinsamem Verzeichnis werden einmal gezeigt.</li>
         </ul>
         <p>Unter <a href="#settings?tab=profile">Einstellungen › Profil</a> lässt sich die Übersicht als Startseite wählen.</p>`
   },
   {
      id: 'now', title: 'Programm',
      html: `
         <p>Zeigt für alle in der Weboberfläche sichtbaren Kanäle die Sendung zu einem Zeitpunkt – standardmäßig <b>jetzt</b>.
         Laufende Sendungen haben einen Fortschrittsbalken.</p>
         <ul>
            <li><b>Jetzt</b> – die aktuell laufenden Sendungen.</li>
            <li><b>nachfolgend</b> – die jeweils nächste Sendung pro Kanal.</li>
            <li><b>Datum/Zeit</b> – beliebigen Zeitpunkt innerhalb der vorhandenen EPG-Daten wählen.</li>
            <li><b>Schnellzeiten</b> – eigene Zeiten (z.B. Primetime=20:15) oder gespeicherte Suchen (z.B. Tipps=@Tipps),
                festgelegt unter <a href="#settings?tab=profile">Einstellungen › Profil</a>. Auf dem Handy erscheinen sie als Auswahlliste.</li>
            <li><b>Kanalgruppe</b> – zeigt nur die Sendungen einer Gruppe (z.B. HD+, ORF), gilt nicht für die Schnellwahl-Suchen. Die Auswahl bleibt im Browser gespeichert. Die Gruppen kommen aus der channels.conf des VDR.</li>
            <li><b>Live</b> – der Knopf auf den Kacheln laufender Sendungen spielt den Sender im Browser ab
                (siehe <a href="#help?t=streaming">Streaming im Browser</a>).</li>
         </ul>
         <h4>Tastatur</h4>
         <table class="help-table">
            <tr><th>Pfeiltasten</th><td>von Karte zu Karte (die erste Taste wählt die erste Karte)</td></tr>
            <tr><th>Pos1 / Ende</th><td>erste / letzte Karte</td></tr>
            <tr><th>Enter</th><td>Detailansicht</td></tr>
            <tr><th>Strg + Pfeiltasten</th><td>Seite scrollen</td></tr>
         </table>`
   },
   {
      id: 'magazine', title: 'Magazin',
      html: `
         <p>Das Programm als Raster: je Kanal eine Spalte, die Zeit läuft nach unten (2 Pixel pro Minute).
         Die Höhe einer Sendung entspricht ihrer Dauer, deshalb liegen die Sendungen verschiedener Kanäle zeitlich exakt nebeneinander.</p>
         <ul>
            <li>Scrollen in beide Richtungen; Kanalköpfe und Zeitachse bleiben dabei stehen.</li>
            <li>Die rote Linie markiert die aktuelle Uhrzeit, Tageswechsel und Schnellzeiten sind als Linien eingezeichnet.</li>
            <li><b>−1 Tag / Jetzt / +1 Tag</b>, Datum/Zeit und die Kanalauswahl springen direkt an die gewünschte Stelle.</li>
            <li><b>Kanalgruppe</b> – zeigt nur die Kanäle einer Gruppe (z.B. HD+, ORF). Die Auswahl bleibt im Browser gespeichert. Die Gruppen kommen aus der channels.conf des VDR.</li>
            <li>Sehr kurze Sendungen werden kompakt dargestellt; am Desktop zeigt das Überfahren mit der Maus den ganzen Eintrag.</li>
            <li>Die Daten werden beim Scrollen blockweise nachgeladen.</li>
         </ul>`
   },
   {
      id: 'timeline', title: 'Zeitleiste',
      html: `
         <p>Das Programm als Zeitstrahl: je Kanal eine Zeile, die Zeit läuft von links nach rechts (4 Pixel pro Minute).
         Die Breite einer Sendung entspricht ihrer Dauer.</p>
         <ul>
            <li>Scrollen in beide Richtungen; Kanalspalte und Zeitachse bleiben dabei stehen.</li>
            <li>Die rote Linie markiert die aktuelle Uhrzeit, Tageswechsel und Schnellzeiten sind als Linien eingezeichnet.</li>
            <li><b>−1 Tag / Jetzt / +1 Tag</b>, Datum/Zeit, Kanalauswahl und Schnellzeiten springen direkt an die gewünschte Stelle.</li>
            <li><b>Kanalgruppe</b> – zeigt nur die Kanäle einer Gruppe (z.B. HD+, ORF). Die Auswahl bleibt im Browser gespeichert. Die Gruppen kommen aus der channels.conf des VDR. Ohne Filter steht vor jeder Gruppe eine Überschrift,
                jeweils dort, wo die Gruppe in der Kanal-Reihenfolge wechselt.</li>
            <li>Schmale Sendungen zeigen nur den Titel; der Tooltip bzw. das Überfahren mit der Maus zeigt den ganzen Eintrag.</li>
         </ul>
         <h4>Infofeld</h4>
         <p>Ein Klick auf eine Sendung zeigt ihre wichtigsten Daten in einem Feld über dem Raster – Bild, Zeit, Titel,
         Kurztext, Genre und den Anfang der Beschreibung. <b>Details</b> bzw. ein Doppelklick öffnet die Detailansicht,
         <b>Live</b> (bei laufenden Sendungen) spielt den Sender im Browser ab (siehe <a href="#help?t=streaming">Streaming im Browser</a>).
         Der Schalter <span class="kbd"><svg class="icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><circle cx="12" cy="12" r="9.5"/><path d="M12 11v6M12 7.5v.01"/></svg> Auto/Ein/Aus</span> in der Werkzeugleiste legt fest, wann das Feld verwendet wird
         (gespeichert je Gerät):</p>
         <table class="help-table">
            <tr><th>Auto</th><td>nur bei großen Fenstern (ab 900×700), sonst die Detailansicht</td></tr>
            <tr><th>Ein</th><td>immer das Infofeld – am Handy in kompakter Form</td></tr>
            <tr><th>Aus</th><td>immer die Detailansicht</td></tr>
         </table>
         <p>Ein offenes Infofeld bleibt offen: beim nächsten Aufruf der Zeitleiste zeigt es wieder die zuletzt gewählte
         Sendung (gespeichert je Browser), bis es über <b>Schließen</b> bzw. Esc geschlossen wird.</p>
         <h4>Tastatur</h4>
         <table class="help-table">
            <tr><th>← / →</th><td>vorherige / nächste Sendung des Kanals (die erste Taste wählt die Sendung links im Bild)</td></tr>
            <tr><th>↑ / ↓</th><td>Kanal darüber / darunter, die Zeitspalte bleibt dabei erhalten; Kanäle ohne Daten werden übersprungen</td></tr>
            <tr><th>Bild ↑ / Bild ↓</th><td>eine Bildschirmseite Kanäle</td></tr>
            <tr><th>Pos1</th><td>die laufende Sendung des Kanals</td></tr>
            <tr><th>Enter</th><td>Infofeld bzw. Detailansicht; ein offenes Infofeld folgt der Auswahl</td></tr>
            <tr><th>Esc</th><td>Infofeld schließen</td></tr>
            <tr><th>Strg + Pfeiltasten</th><td>Raster scrollen</td></tr>
         </table>`
   },
   {
      id: 'eventDetail', title: 'Detailansicht',
      html: `
         <p>Alle Informationen zu einer Sendung: Beschreibung, Bewertung, Bild sowie – sofern vom Scraper gefunden –
         Film- oder Serieninformationen mit Schauspielern.</p>
         <h4>Knöpfe</h4>
         <ul>
            <li><b>Aufnehmen</b> – öffnet den Timer-Dialog (rot, wenn bereits ein Timer existiert).</li>
            <li><b>Umschalten</b> – schaltet den gewählten VDR um; bei künftigen Sendungen wird ein Umschalt-Timer angelegt.</li>
            <li><b>Live</b> – zeigt den Sender im Browser (bei laufenden Sendungen, siehe unten).</li>
            <li><b>Wiederholungen</b> – sucht weitere Ausstrahlungen mit exakt diesem Titel.</li>
            <li><b>« / »</b> – vorherige / nächste Sendung auf diesem Kanal (auch mit den Pfeiltasten).</li>
         </ul>
         <div id="h_live">
            <h4>Live-TV im Browser</h4>
            <p>Der Knopf <b>Live</b> erscheint bei laufenden Sendungen und spielt den Sender im Browser ab (auch iPhone/iPad) –
            Voraussetzungen und Einstellungen unter <a href="#help?t=streaming">Streaming im Browser</a>.</p>
         </div>
         <div id="h_constabel">
            <h4>Constabel Episodenliste</h4>
            <p>Bei Serien werden die bei <a href="https://www.eplists.de" target="_blank" rel="noopener">eplists.de (Constabel)</a> gepflegten Episoden angezeigt.
            Über <i>bearbeiten</i> und <i>Link erzeugen</i> kann die Liste direkt dort gepflegt werden – dafür musst du dort angemeldet sein.
            Einen Login-Link kannst du unter <a href="#settings?tab=profile">Einstellungen › Profil</a> hinterlegen.</p>
         </div>`
   },
   {
      id: 'records', title: 'Aufnahmen',
      html: `
         <p>Die Aufnahmen aller registrierten VDRs, aufgebaut wie ein Dateibrowser.</p>
         <ul>
            <li><b>Ordner</b> zeigen die Anzahl der Aufnahmen und das Datum der letzten. Die Pfadleiste oben führt zurück.</li>
            <li><b>Suche</b> – ab zwei Zeichen werden alle Ordner durchsucht (Name, Titel, Untertitel, Ordner).
                Mehrere Wörter müssen alle vorkommen, z.B. <i>tatort borowski</i>.</li>
            <li><b>Sortierung</b> – nach Datum oder Titel; die Auswahl wird im Browser gespeichert.</li>
            <li>Ein Klick auf eine Aufnahme öffnet die Detailansicht mit <b>Abspielen</b> (auf dem VDR), <b>Im Browser abspielen</b>
                (siehe <a href="#help?t=streaming">Streaming im Browser</a>), <b>Umbenennen/Verschieben</b> und <b>Löschen</b>.</li>
            <li><b>Auswählen</b> schaltet in den Auswahlmodus: mehrere Aufnahmen auf einmal verschieben oder löschen.</li>
         </ul>
         <div id="h_recRefresh">
            <h4>neu laden</h4>
            <p>Fordert alle VDRs auf, ihre Aufnahmeverzeichnisse neu einzulesen. Nach 5 Sekunden wird die Liste neu geladen,
            da es keine Rückmeldung gibt, wann die VDRs damit fertig sind.</p>
         </div>
         <div id="h_recMove">
            <h4>Umbenennen / Verschieben</h4>
            <p>Ordner werden mit „/“ getrennt; nicht vorhandene Ordner werden angelegt. Die Umbenennung führt der VDR aus –
            bis sie dort erledigt ist, ist die Aufnahme kurz ausgegraut.</p>
         </div>`
   },
   {
      id: 'streaming', title: 'Streaming im Browser',
      html: `
         <p>Aufnahmen und laufende Sendungen lassen sich direkt im Browser ansehen – am PC, Tablet und auf dem Handy,
         auch auf iPhone und iPad. Dafür setzt ffmpeg auf dem epgd-Host das Video in einen HLS-Stream um, den alle
         aktuellen Browser abspielen.</p>
         <ul>
            <li><b>Aufnahmen</b>: Knopf <b>Im Browser abspielen</b> in der Detailansicht einer Aufnahme. Springen mit dem
                Schieberegler und den Knöpfen (±1 / ±10 Minuten).</li>
            <li><b>Live-TV</b>: Knopf <b>Live</b> bei laufenden Sendungen – in der Detailansicht, auf den Kacheln der
                Programm-Ansicht und im Infofeld der Zeitleiste. Bis zu 30 Minuten zurückspulen (Timeshift),
                <b>● Live</b> springt wieder zum aktuellen Bild bzw. startet einen beendeten Stream neu. Das Bild läuft
                etwa 6 bis 15 Sekunden hinter dem Fernseher.</li>
            <li>Beides braucht das Benutzerrecht <i>Aufnahmen</i>.</li>
         </ul>
         <div id="h_streamReq">
            <h4>Voraussetzungen</h4>
            <ul>
               <li><b>ffmpeg</b> (mit ffprobe) auf dem epgd-Host – fehlt es, sagt der Player, welches Paket nötig ist.</li>
               <li>Aufnahmen: das Videoverzeichnis des VDR muss auf dem epgd-Host erreichbar sein (lokal oder per NFS).</li>
               <li>Live-TV: auf einem VDR läuft das Plugin <b>streamdev-server</b> mit eingeschaltetem <b>HTTP-Server</b>
                   (Standard-Port 3000) und der epgd-Host ist in <code>streamdevhosts.conf</code> freigegeben.
                   Das VTP-Protokoll (Port 2004) der streamdev-clients kann ffmpeg nicht lesen.
                   Den HTTP-Server schaltet man im Plugin-Setup am OSD ein (wirkt sofort) oder bei gestopptem VDR in der
                   <code>setup.conf</code> (<code>streamdev-server.StartHTTPServer = 1</code>) – der VDR schreibt die
                   setup.conf beim Beenden zurück.</li>
            </ul>
         </div>
         <div id="h_streamSettings">
            <h4>Einstellungen</h4>
            <p>Unter <a href="#settings?tab=system">Einstellungen › System</a>:</p>
            <table class="help-table">
               <tr id="h_p_liveStreamUrl"><th>Stream-URL von streamdev-server</th><td>wo der VDR für Live-TV erreicht wird, z.B. <code>http://vdr:3000/TS/</code> –
                  die Kanal-ID wird angehängt, alternativ setzt der Platzhalter <code>{channelid}</code> sie an beliebiger Stelle ein.
                  Leer = Live-TV aus (kein Knopf <b>Live</b>).<br>
                  <b>Vorbelegung:</b> solange der Wert nie gespeichert wurde, prüft epghttpd beim Start (und danach alle
                  5 Minuten) die angemeldeten VDRs der Reihe nach auf Port 3000 und trägt den ersten, der antwortet, ein.
                  Ein selbst gespeicherter Wert – auch ein leerer – wird nie überschrieben.</td></tr>
               <tr id="h_p_streamEncoder"><th>Browser-Streams umkodieren mit</th><td><i>automatisch</i> nimmt die GPU per VAAPI, wenn ein kurzer Test klappt,
                  sonst die CPU per x264. Zur Auswahl stehen nur die Verfahren, die auf dem epgd-Host funktionieren.</td></tr>
               <tr id="h_p_streamX264Preset"><th>x264-Preset</th><td>nur für x264: schnellere Presets brauchen weniger CPU, dafür steigt die Bitrate.</td></tr>
               <tr id="h_p_streamMaxHeight"><th>Browser-Streams verkleinern auf</th><td>umkodierte Streams auf diese Höhe verkleinern (spart CPU und Bandbreite,
                  z.B. unterwegs); bei einer kleineren Höhe als die des Senders wird auch sonst nur kopiertes Video umkodiert.</td></tr>
            </table>
         </div>
         <div id="h_streamEncode">
            <h4>Kopieren oder umkodieren</h4>
            <ul>
               <li><b>Kopiert</b> wird progressives H.264 mit IDR-Frames (z.B. ZDF HD, 720p) – das kostet fast keine CPU.</li>
               <li><b>Umkodiert</b> werden 1080i (deinterlaced), SD in MPEG-2 und Sender ohne IDR-Frames (z.B. Das Erste HD,
                   phoenix HD) – deren Segmente kann der Browser sonst nicht dekodieren (<i>bufferAppendError</i>).
                   Das Ergebnis der Prüfung eines Senders merkt sich epghttpd einen Tag lang, dadurch startet der Stream beim
                   nächsten Mal schneller.</li>
               <li>Mit <b>VAAPI</b> (z.B. Intel-Grafik, Treiber <code>i965-va-driver</code> für ältere bzw.
                   <code>intel-media-va-driver</code> für neuere CPUs) dekodiert, deinterlaced und kodiert die GPU – ein 1080i-Stream
                   braucht dann nur wenige Prozent eines CPU-Kerns. Mit <b>x264</b> sind es ein bis zwei Kerne.</li>
               <li>Der Player zeigt unten das Format und das Verfahren an, z.B. <i>H264 720p, umkodiert (GPU)</i>.</li>
               <li>UHD (H.265) wird nicht unterstützt.</li>
            </ul>
         </div>
         <div id="h_streamTuner">
            <h4>Tuner und Sitzungen</h4>
            <ul>
               <li>Jeder Live-Stream belegt einen Tuner des VDR (wie ein streamdev-client). Wird er für eine Aufnahme gebraucht,
                   endet der Stream und der Player meldet das.</li>
               <li>Beim Schließen des Players endet der Stream sofort, nach einem Verbindungsabbruch nach 30 Sekunden
                   (Aufnahmen: 60 Sekunden). Höchstens 4 Streams laufen gleichzeitig, ein weiterer beendet den ältesten.</li>
            </ul>
         </div>`
   },
   {
      id: 'timer', title: 'Timer',
      html: `
         <h4>Wie Timer entstehen</h4>
         <p>Legst du einen Timer für eine Sendung an, wird ein Eintrag mit der Event-ID gespeichert – ohne Zeiten.
         Übernimmt ein VDR (Plugin epg2vdr) den Auftrag, legt er den Timer mit seinen eigenen Funktionen an; Zeiten und Titel kommen also vom VDR.
         Danach werden die Daten des VDR-Timers in die Liste übernommen.</p>
         <h4>Die Reiter</h4>
         <ul>
            <li><b>Timer</b> – alle Timer, die auf ihre Ausführung warten oder gerade aufnehmen.</li>
            <li><b>Suchtimer</b> – gespeicherte Suchkriterien, aus deren Treffern regelmäßig automatisch Timer erzeugt werden.
                Unterschieden werden Aufnahme-, Umschalt-Suchtimer und <i>gespeicherte Suchen</i> (nur für die Suche bzw. Schnellzeiten).
                Über ⌄ siehst du die erzeugten Timer bzw. die Treffer.</li>
            <li><b>kürzliche Aufträge</b> – kürzlich ausgeführte Timer, auch gelöschte oder fehlgeschlagene.</li>
            <li><b>Auftragshistorie</b> – alle jemals aufgenommenen Timer. Neue Treffer von Suchtimern werden damit verglichen
                und verworfen, wenn sie schon aufgenommen wurden. Status <i>Timer abgelehnt</i>: die Sendung eines
                Suchtimer-Timers ist nicht mehr im EPG (entfallen oder vom Anbieter neu angelegt), der Timer wurde daher wieder entfernt.
                Über die Auswahl im Spaltenkopf <i>Status</i> filterst du nach Status. Mit <i>bearbeiten</i> kannst du Einträge
                markieren – auch alle oder eine ganze Status-Gruppe – und gemeinsam löschen.</li>
            <li><b>asynchrone Aufträge</b> – neue oder gelöschte Timer, die ein VDR noch nicht abgeholt hat.</li>
            <li><b>Meldungen</b> – Meldungen von epgd zu Timern (Suchtimer-Aktionen, Timerkonflikte); als gelesen markieren
                oder löschen. Ältere Meldungen löscht epgd nach der unter <i>Einstellungen → System</i> eingestellten Zahl von Tagen.</li>
         </ul>
         <div id="h_sTimer">
            <h4>Der Suchtimer-Dialog</h4>
            <p>Die Suchkriterien entsprechen denen der <a href="#help?t=search">Suche</a>. Zusätzlich:</p>
         </div>
         <div id="h_sTRepeat">
            <h5>Wiederholungen vermeiden</h5>
            <p>Jeder Treffer wird anhand von Titel und/oder Kurztext mit vorhandenen und bereits geplanten Aufnahmen verglichen.
            Doppelte Treffer werden verworfen.</p>
         </div>
         <div id="h_sTChFormat">
            <h5>bevorzugtes Sendeformat</h5>
            <p>Läuft eine Sendung auf einem SD- und einem HD-Sender, bestimmt die Reihenfolge (z.B. <i>HD,SD</i>), welche aufgenommen wird.</p>
         </div>
         <div id="h_sTWakeup">
            <h5>Wecken (Std. vorher)</h5>
            <p>Nur bei einem festen VDR (nicht <i>Auto</i>) und Aufnahme: solange der VDR den Timer noch nicht übernommen hat,
            weckt epgd ihn per Wake-on-LAN, sobald der Timer in weniger als dieser Anzahl Stunden beginnt.
            Leer bedeutet, dass der Wert aus <i>Einstellungen › System</i> gilt (im Feld grau angezeigt),
            <i>0</i> schaltet das Wecken ab.</p>
            <p>Bei einem Suchtimer gilt der Wert für die Timer, die er ab dann neu anlegt.</p>
            <p>Der VDR wird nur zur Übernahme geweckt; zur Aufnahme selbst muss er sich über seinen eigenen Wakeup-Mechanismus wecken.</p>
         </div>
         <div id="h_sTNameMode">
            <h5>Ermittlung des Dateinamens</h5>
            <p>Der Dateiname wird – außer im Modus <i>VDR</i> – vom Python-Skript <code>/etc/epgd/recording.py</code> ermittelt und kann bereits Ordner enthalten.</p>
            <ul>
               <li><b>VDR</b> – der VDR vergibt den Namen, nur das Verzeichnis wird vorangestellt.</li>
               <li><b>Auto</b> – automatische Wahl zwischen Constable, Serie und Kategorisiert.</li>
               <li><b>Constable</b> – Titel/Staffel/Teil/Untertitel aus den Constabel-Daten, sofern vorhanden.</li>
               <li><b>Serie</b> – Titel/Untertitel ohne Constabel-Daten.</li>
               <li><b>Kategorisiert</b> – nach Film-Kategorie: Kategorie/Titel.</li>
               <li><b>Usermode</b> – eigene Logik im Python-Skript.</li>
               <li><b>Template</b> – frei definierbar mit Platzhaltern wie <code>%title%</code> oder <code>%season%</code>; die Liste erscheint unter „Platzhalter“.</li>
            </ul>
            <p><b>Verzeichnis</b> wird dem ermittelten Namen vorangestellt – vorhandene Ordner werden vorgeschlagen, neue entstehen automatisch.</p>
            <p><b>VDR</b>: ein bestimmter VDR oder <i>Auto</i> – dann wird ein gerade freier VDR beauftragt.</p>
         </div>
         <div id="h_sTVps">
            <h5>VPS</h5>
            <p>Mit VPS folgt die Aufnahme dem tatsächlichen Beginn und Ende der Sendung, auch wenn sie sich verschiebt.
            Der Timer startet zur VPS-Zeit, Vor- und Nachlauf des VDR entfallen.</p>
            <ul>
               <li><b>Voraussetzung</b>: Der Sender strahlt die VPS-Zeit <i>und</i> den Status der laufenden Sendung aus, und auf dem
                   aufnehmenden VDR läuft epg2vdr ab 1.2.33. Fehlt der Status, startet die Aufnahme <b>nicht</b> – neue Sender daher
                   zuerst mit einem zusätzlichen normalen Timer prüfen.</li>
               <li><b>Noch keine VPS-Zeit</b>: Sie kommt aus dem DVB-EPG und liegt meist erst einige Tage vorher vor. Bis dahin ist es ein
                   normaler Timer mit Vor- und Nachlauf, der automatisch umgestellt wird (nicht bei Wiederholungstimern).</li>
               <li><b>Vorgabe je Kanal</b>: VPS lässt sich unter <i>Einstellungen → Kanäle</i> bei den EPG-Quellen eines Kanals einschalten,
                   der Haken bei einer der Quellen genügt. Suchtimer legen Timer auf diesem Kanal dann immer mit VPS an, auch wenn es beim
                   Suchtimer nicht gesetzt ist. Bei neuen Timern aus dem EPG ist VPS vorausgewählt und lässt sich abwählen.
                   Bestehende Timer bleiben unverändert.</li>
            </ul>
         </div>`
   },
   {
      id: 'search', title: 'Suche',
      html: `
         <p>Gezielte Suche im EPG. Unter <b>Optionen</b> stehen dieselben Kriterien wie bei Suchtimern zur Verfügung.
         Eine Suche kann gespeichert und über <i>Gespeicherte Suchen</i> wieder aufgerufen oder als Schnellzeit (@Name) verwendet werden.
         <i>Als Suchtimer anlegen</i> macht daraus einen Aufnahme-Suchtimer.</p>
         <div id="h_sExpr">
            <h4>Suchausdruck und Suchmodus</h4>
            <p>Der Begriff wird – je nach Auswahl – im Titel, Kurztext, in der Beschreibung und/oder bei den Darstellern gesucht:</p>
            <ul>
               <li><b>exakte Übereinstimmung</b> – das Feld muss genau dem Begriff entsprechen.</li>
               <li><b>regulärer Ausdruck</b> – regulärer Ausdruck der Datenbank (SQL <code>REGEXP</code>), z.B. <code>^Tatort</code>.</li>
               <li><b>Muster</b> – Platzhalter wie in SQL LIKE: <code>%</code> beliebig viele Zeichen, <code>_</code> genau ein Zeichen.</li>
               <li><b>enthalten in</b> – der Begriff muss nur enthalten sein.</li>
               <li><b>PCRE Ausdruck</b> – regulärer Ausdruck per SQL <code>RLIKE</code> (bei MariaDB Perl-kompatibel).</li>
            </ul>
         </div>
         <div id="h_sTAdv">
            <h4>erweitert</h4>
            <p><b>Folge</b> wird mit dem Namen der Folge verglichen, bei Sendungen ohne Seriendaten mit dem Kurztext.</p>
            <p><b>Staffel, Folgen-Nummer und Jahr</b> akzeptieren eine Zahl oder einen Bereich:
            <i>5</i> = genau 5, <i>2-</i> = ab 2, <i>-2012</i> = bis einschließlich 2012, <i>5-10</i> = 5 bis 10.</p>
            <p><b>Kategorie und Genre</b> bieten alle Werte an, die aktuell in den EPG-Daten vorkommen.</p>
            <p><b>Tipp</b>: Die Sendung muss einer der gewählten Tipp-Kategorien entsprechen.</p>
            <p><b>Ignoriere fehlende EPG Info</b>: Staffel, Folge, Kategorie, Tipp und Jahr gelten als Treffer, wenn die Sendung dazu keine Angabe hat.</p>
         </div>
         <div id="h_sTChannels">
            <h4>Kanal</h4>
            <p>Die Suche auf bestimmte Kanäle einschränken oder Kanäle ausschließen.
            <b>Kanal von/bis</b> berücksichtigt nur Kanäle ab bzw. bis zur angegebenen Nummer (einschließlich).</p>
         </div>
         <div id="h_sTime">
            <h4>Sendungsbeginn</h4>
            <p>Zeitspanne, in der die Sendung beginnen muss, optional eingeschränkt auf Wochentage.
            Bei gespeicherten Suchen kann das Ergebnis zusätzlich auf die nächsten <i>N</i> Tage begrenzt werden –
            z.B. <i>1</i> für eine „Heute Abend“-Favoritensuche.</p>
         </div>`
   },
   {
      id: 'options', title: 'Einstellungen',
      html: `
         <ul>
            <li><b>Profil</b> – persönliche Einstellungen: Startseite, Schnellzeiten, Standardwerte für Timer, E-Mail-Benachrichtigungen u.a.
                Gespeichert werden nur geänderte Werte.</li>
            <li><b>Kanäle</b> – Reihenfolge und Sichtbarkeit der Kanäle in der Weboberfläche (Details unten).</li>
            <li><b>Benutzer</b> – Benutzer der Weboberfläche mit ihren Rechten. Ein Recht schließt seine Unterrechte ein.
                Bearbeiten kann sie nur ein <a href="#help?t=p_needLogin">Admin</a>.</li>
            <li><b>System</b> – Login-Pflicht und alle Parameter des epgd-Backends, darunter die Einstellungen für das
                <a href="#help?t=streaming">Streaming im Browser</a>.
                Die Login-Pflicht lässt sich nur einschalten, wenn es einen aktiven Benutzer gibt.</li>
            <li><b>VDRs</b> – die VDRs mit epg2vdr und der epgd selbst.</li>
         </ul>
         <div id="h_optChannels">
            <h4>Kanäle</h4>
            <ul>
               <li>Der Haken steuert die Anzeige im Web-Interface.</li>
               <li>Der Name kommt aus der Kanalliste des VDR (epg2vdr mit aktivem EPG-Handler) und passt so zu den Kanallogos
                   des OSD, er wird hier nur angezeigt.</li>
               <li>Rechts stehen die Quellen des Kanals mit ihrem Merge-Wert aus der channelmap
                   (0 kein Merge, 1 führend, 2 Fallback, 3 Fallback + Bilder, siehe <i>EPG Merge</i>).</li>
               <li><b>Kanallogos</b> (im Menü <i>Aktionen</i>): Mit zentraler Kanalliste lassen sich die Logos zentral pflegen und an die
                   VDRs verteilen, siehe <a href="#help?t=chLogos">Kanallogos</a>.</li>
               <li><b>EPG-Quellen</b>: Das Stift-Symbol eines Kanals ordnet ihm die Quellen zu, mit der ID des Kanals beim Anbieter,
                   Merge und VPS. Für tvm und sngtv holt der epgd täglich deren Kanallisten: das ID-Feld sucht darin nach Name
                   oder ID, die besten Treffer für den Kanal stehen oben. Kanäle ohne Zuordnung sind markiert, die Auswahl <i>Ohne EPG-Quelle</i> neben dem Filter zeigt nur diese. Beim Speichern
                   werden nur die betroffenen Zeilen der <code>channelmap.conf</code> geändert, die vorherige Fassung bleibt als
                   <code>channelmap.conf.bak</code> erhalten. Der epgd lädt die Sendungen der geänderten Quellen danach neu.</li>
               <li><b>VPS</b> (bei den EPG-Quellen): Vorgabe für neue Timer des Kanals, siehe <a href="#help?t=sTVps">VPS</a>.</li>
               <li><b>Fehler</b>: So markierte Kanäle haben eine fehlerhafte Zuordnung, z.B. eine ungültige oder dem Anbieter unbekannte ID,
                   einen falschen Merge-Wert oder eine Quelle ohne Plugin. Ein Klick darauf zeigt die Ursache, <i>Fehlerhaft</i> zeigt nur
                   diese Kanäle. Syntaxfehler der <code>channelmap.conf</code> stehen mit Zeilennummer über der Liste.</li>
               <li>Wird ein Kanal aus der Liste entfernt, werden seine Zeilen in der <code>channelmap.conf</code> mit
                   <code>//-</code> auskommentiert und bei seiner Rückkehr wieder aktiviert. Bei Kanälen unter <i>Nicht in der
                   Kanalliste</i> geht das über das Papierkorb-Symbol.</li>
               <li>Die Auswahl <i>Ohne Logo</i> neben dem Filter zeigt die Kanäle, für die keine Logo-Datei gefunden wird.</li>
               <li>Ein Klick auf das Logo zeigt, wie es gesucht wird (Schlüssel, Verzeichnis, Datei).</li>
               <li>Das Kästchen über der Liste blendet alle angezeigten Kanäle ein oder aus, das in der Titelzeile einer Gruppe
                   nur deren Kanäle. Mit Filter wirken beide nur auf die gefilterten.</li>
            </ul>
            <h5>Zentrale Kanalliste</h5>
            <ul>
               <li>Beim ersten Öffnen der Seite werden die Kanäle einmalig vom Master-VDR geholt (inkl. Empfangsdaten), die
                   bisherige Reihenfolge der Weboberfläche bleibt erhalten. Danach wird die Liste hier gepflegt. An den VDRs
                   ändert sich dadurch noch nichts.</li>
               <li>Kanäle lassen sich an jede Stelle ziehen, auch in eine andere Gruppe (oder über das Ordner-Symbol).
                   Am Griff einer Gruppe wird die ganze Gruppe verschoben.</li>
               <li>Gruppen können angelegt, umbenannt und aufgelöst werden. Mit <i>Kanalnummern ab</i> beginnt die Gruppe bei
                   dieser Nummer.</li>
               <li><b>Speichern</b> gibt die Liste frei. VDRs, bei denen das unter <i>VDRs</i> eingeschaltet ist, übernehmen
                   sie (verbundene sofort oder nach wenigen Minuten, andere beim nächsten Start).</li>
               <li>Unter <i>Aktionen</i>: <b>Von channelpedia importieren …</b> holt neue Kanäle und geänderte
                   Empfangsdaten von channelpedia.yavdr.com, der Name vorhandener Kanäle bleibt erhalten. Kanäle, die schon in der Liste sind, sind als <i>vorhanden</i> markiert.
                   Radio, verschlüsselte und vorhandene Kanäle lassen sich ein- und ausblenden. Der Filter ist ein regulärer
                   Ausdruck für Name oder Gruppe (z.B. <code>^sat|hd$</code>). Übernommen wird erst mit dem Speichern. EPG vom
                   epgd bekommen neue Kanäle nur, wenn ihnen eine EPG-Quelle zugeordnet ist.</li>
               <li>Das Papierkorb-Symbol entfernt einen Kanal beim nächsten Speichern aus der Liste, bis dahin lässt es sich
                   zurücknehmen. Auf den VDRs wird er nur gelöscht, wenn das dort eingeschaltet ist.</li>
               <li>Unter <i>Aktionen</i>: <b>Mit VDR abgleichen …</b> zeigt die Unterschiede zur Kanalliste des Master-VDR: neue, umbenannte und fehlende
                   Kanäle, Empfangsdaten, Gruppen und Reihenfolge. Jede Änderung lässt sich einzeln auswählen. Übernommen wird erst
                   mit dem Speichern. Bekommt ein Kanal einen ganz anderen Namen, hat oft der Sender gewechselt, dann auch seine
                   EPG-Quellen prüfen.</li>
               <li>Unter <i>Aktionen</i>: <b>channelmap.conf neu einlesen</b> ist nur nach Änderungen von Hand nötig. Der epgd übernimmt die Datei sofort,
                   während eines laufenden Updates erst danach.</li>
               <li><i>Nicht in der Kanalliste</i>: Kanäle, die nur in der channelmap stehen.</li>
               <li>Antwortet kein Master-VDR, kann die Liste nicht geholt werden. Bis dahin lassen sich Kanäle nur innerhalb ihrer
                   Gruppe verschieben, die Reihenfolge kann über die <i>Referenzliste</i> (channels.conf eines VDR oder eingefügter
                   Text) übernommen werden.</li>
            </ul>
         </div>
         <div id="h_chLogos">
            <h4>Kanallogos</h4>
            <p>Zu finden unter <i>Kanäle › Aktionen › Kanallogos</i>, nur mit zentraler Kanalliste. Jede Änderung wird sofort
            gespeichert und gilt für das Web-Interface, für die VDRs erst nach dem <i>Ausrollen</i>.</p>
            <h5>Der Reihe nach</h5>
            <ol>
               <li><b>Bisherige importieren</b>: übernimmt die Logos aus dem bisherigen Logo-Verzeichnis in die Datenbank, auch die
                   früherer Kanäle, die noch in Aufnahmen oder der Liste erledigter Timer vorkommen. Bereits importierte bleiben unverändert.</li>
               <li><b>Neue laden</b>: Der epgd lädt die Logos der Kanäle aus dem Internet. Quelle ist das freie Projekt
                   <a href="https://github.com/picons/picons" target="_blank" rel="noopener">picons/picons</a> auf GitHub, nur die Logos der eigenen
                   Kanäle werden geladen (Adresse unter <i>Einstellungen › System</i>).
                   Danach geschieht das wöchentlich und nach Änderungen der Kanalliste von selbst.</li>
               <li><b>Auswählen</b>: Ein Klick auf ein Logo wählt es für den Kanal aus, das verwendete ist markiert. Für alle auf einmal:
                   <i>Alle bisherigen behalten</i> und <i>Alle passenden neuen</i> (ohne die zu prüfenden).</li>
               <li><b>Logos zentral pflegen</b> einschalten: Erst damit verwendet das Web-Interface diese Logos, sonst weiter
                   die aus dem Logo-Verzeichnis.</li>
               <li><b>Ausrollen</b>: gibt die verwendeten Logos für die VDRs frei.</li>
            </ol>
            <h5>Auswahl</h5>
            <ul>
               <li><b>Bisher</b> ist das importierte, <b>Neu</b> das aus dem Internet und <b>Eigenes</b> ein mit dem Plus-Symbol hochgeladenes Logo
                   (SVG oder PNG).</li>
               <li>Ohne Auswahl gilt das eigene, dann das bisherige, zuletzt das neue, dieses nur, wenn sein Name zum Kanal passt.</li>
               <li><b>Fassung der neuen Logos</b>: gilt für alle neuen Logos, in Klammern die Zahl der Kanäle, für die es sie gibt. Fehlt sie,
                   wird <i>Standard</i> verwendet. Ausnahmen lassen sich am Kanal einstellen (<i>wie oben</i> folgt der allgemeinen Fassung).</li>
               <li><b>prüfen</b>: Der Name des neuen Logos passt nicht zum Kanal, oder der Kanal wurde seit der Auswahl umbenannt. Neue
                   Sender übernehmen oft die Kanal-ID eines alten. Nach einer Auswahl verschwindet die Markierung.</li>
               <li>Wird ein Kanal aus der Kanalliste entfernt, bleibt sein Logo für alte Aufnahmen und erledigte Timer erhalten.</li>
            </ul>
            <h5>Verteilung an die VDRs</h5>
            <ul>
               <li>Je VDR unter <i>Einstellungen › VDRs</i> mit <i>Kanallogos auf diesen VDR schreiben</i> einschalten. Der Schalter erscheint,
                   sobald der VDR ein epg2vdr hat, das Logos schreiben kann.</li>
               <li>Das <b>Logo-Verzeichnis</b> muss leer sein oder von epg2vdr stammen, fremde Dateien werden weder überschrieben noch gelöscht.
                   Ohne Angabe gilt die Vorgabe von epg2vdr. Nach einem Wechsel bleibt das alte Verzeichnis bestehen.</li>
               <li>Die Dateien heißen wie die Kanal-ID, dazu gibt es Links mit dem Namen des Kanals. Skins und Plugins müssen auf das
                   Verzeichnis eingestellt werden (danach den VDR neu starten), aber erst, wenn die Logos dort liegen. Beispiel für das
                   Verzeichnis <code>/var/cache/vdr/channellogos</code>, Dateien in <code>/etc/vdr/conf.d</code>:
                  <ul>
                     <li>skindesigner (<code>50-skindesigner.conf</code>): <code>--logopath=/var/cache/vdr/channellogos</code></li>
                     <li>osd2web (<code>50-osd2web.conf</code>): <code>-l /var/cache/vdr/channellogos</code> und zusätzlich <code>-i</code>
                         (Suche nach der Kanal-ID, sonst fehlen die Logos von Kanälen mit „/“ im Namen)</li>
                  </ul></li>
               <li><b>Neustart des VDR</b>: skindesigner behält geladene Logos im Speicher. Ein <i>geändertes</i> Logo erscheint im OSD deshalb
                   erst nach einem Neustart des VDR, das Logo eines Kanals, der bisher keines hatte, auch ohne. osd2web und das
                   Web-Interface brauchen keinen Neustart.</li>
            </ul>
         </div>
         <div id="h_optVdrs">
            <h4>VDRs</h4>
            <ul>
               <li>Alle Einträge der Tabelle vdrs: die VDRs mit epg2vdr und der epgd selbst.</li>
               <li>Ein gelöschter VDR trägt sich beim nächsten Start bzw. Update von epg2vdr wieder ein.</li>
               <li><b>Fehlende Kanäle anlegen und vorhandene aktualisieren</b>: Der VDR legt Kanäle der zentralen Kanalliste an,
                   die ihm fehlen, aber nur wenn er ihre Quelle (z.B. S19.2E) empfangen kann. Bei vorhandenen aktualisiert er die
                   Empfangsdaten, außer denen, die VDR selbst pflegt (VDR-Setup <i>Kanäle aktualisieren</i>). Ohne das Sortieren
                   kommen neue Kanäle ans Ende ihrer Gruppe.</li>
               <li><b>Kanäle nach der zentralen Kanalliste sortieren</b>: Der VDR übernimmt Reihenfolge und Gruppen der unter
                   <i>Kanäle</i> gepflegten Liste. Kanäle, die nicht in der Liste
                   stehen, kommen ans Ende in die Gruppe <i>Lokal</i>. Der vorherige Stand liegt auf dem VDR neben der channels.conf als
                   <code>channels.conf.epg2vdr.bak</code>.</li>
               <li><b>Kanallogos auf diesen VDR schreiben</b>: Der VDR übernimmt die ausgerollten Logos,
                   siehe <a href="#help?t=chLogos">Kanallogos</a>.</li>
               <li><b>Kanäle löschen, die nicht in der zentralen Kanalliste stehen</b>: Nur Kanäle, deren Quelle (z.B. S19.2E) in der
                   Liste vorkommt. Kanäle mit Timer, der laufende Kanal und gerade übertragene bleiben, bis sie frei sind.
                   Wäre mehr als ein Viertel der Kanäle betroffen, löscht der VDR nichts und die Karte bietet
                   <i>Trotzdem löschen</i> an. Der Stand davor liegt in <code>channels.conf.epg2vdr.bak</code>, der vorletzte in
                   <code>channels.conf.epg2vdr.bak.1</code>.</li>
               <li>Diese drei Schalter erscheinen, sobald eine Kanalliste gespeichert ist und der VDR mit epg2vdr ab 1.2.29 verbunden
                   war. Änderungen wirken bei einem laufenden VDR sofort (spätestens nach 5 Minuten), sonst beim nächsten Start.
                   Ausschalten macht nichts rückgängig.</li>
               <li><b>Kanalliste</b> zeigt das letzte Ergebnis. Benutzte Kanäle (auch bei offenem OSD) löscht der VDR später, er
                   versucht es alle 5 Minuten erneut. </li>
               <li><b>Kanäle aktualisieren</b> zeigt die gleichnamige Einstellung aus dem VDR-Setup (<i>DVB</i>). Passt sie nicht zur
                   zentralen Kanalliste, steht der Grund dabei und <i>Umstellen</i> ändert sie am verbundenen VDR. Empfohlen ist beim
                   Master <i>Namen und PIDs</i>, weil der Abgleich dort liest, bei allen anderen <i>nur PIDs</i>, dann kommen die Namen
                   aus der Kanalliste. Legt ein VDR selbst Kanäle an, landen sie beim Sortieren in der Gruppe <i>Lokal</i>.</li>
               <li>Bei nicht verbundenen VDRs prüft epghttpd den SVDRP-Port: <i>Host aus</i> (keine Antwort),
                   <i>Host an, VDR aus</i> (Verbindung abgelehnt) oder <i>VDR läuft, nicht verbunden</i>.</li>
               <li><b>Wecken</b> schickt bei ausgeschaltetem Host ein Wake-on-LAN (nur mit bekannter MAC-Adresse).
                   Läuft der Host und nur VDR nicht (z.B. ein VDR, der nur bei Bedarf gestartet wird), heißt der Knopf
                   <b>VDR starten</b> und ruft das <a href="#help?t=p_vdrStartScript">Start-Skript</a> auf – nur wenn eines eingestellt ist.</li>
               <li><b>Fernbedienung</b> öffnet die Fernbedienung des osd2web-Plugins (<code>http://&lt;IP&gt;:&lt;osd2web-Port&gt;/fb.html</code>)
                   in einem Dialog. Der Knopf ist nur aktiv, wenn
                  <ul>
                     <li>der VDR verbunden ist (Status <i>attached</i>),</li>
                     <li>das osd2web-Plugin ab Version 0.3.7 geladen ist – epg2vdr trägt dann beim Verbinden den
                         osd2web-Port in die Tabelle vdrs ein (Feld <i>osd2web-Port</i>; nach einem Update des Plugins
                         den VDR neu starten),</li>
                     <li>und der Browser den osd2web-Port des VDR direkt erreicht (Antwort innerhalb von 4 Sekunden).
                         Wird das Webinterface per HTTPS aufgerufen, blockiert der Browser den Zugriff auf das per HTTP
                         angebotene osd2web.</li>
                  </ul>
                  Der Tooltip des ausgegrauten Knopfs nennt den Grund.</li>
            </ul>
         </div>
         <h4>Profil im Einzelnen</h4>
         <p>Die <b>?</b>-Knöpfe auf der Einstellungsseite zeigen den jeweiligen Abschnitt.</p>
         <div id="h_p_theme" class="help-param">
            <h5>Darstellung</h5>
            <p>Helles oder dunkles <i>Theme</i>, <i>Automatisch</i> folgt der Einstellung des Betriebssystems. Die
            <i>Akzentfarbe</i> färbt Knöpfe, Links und Markierungen. Beides wird sofort übernommen und gilt nur für diesen
            Browser, <b>Speichern</b> ist nicht nötig.</p>
         </div>
         <div id="h_p_startPage" class="help-param">
            <h5>Startseite</h5>
            <p>Die Seite, die beim Aufruf der Weboberfläche ohne Seitenadresse (z.B. über ein Lesezeichen auf die
            Startadresse) geöffnet wird. Mit <i>zuletzt besuchte Seite</i> geht es dort weiter, wo du in diesem
            Browser aufgehört hast (inkl. Reiter, z.B. Timer › Suchtimer).</p>
         </div>
         <div id="h_p_logoPage" class="help-param">
            <h5>Seite hinter dem Logo</h5>
            <p>Die Seite, die ein Klick auf das Logo oben links öffnet (Vorgabe: Programm). So kann z.B. die
            Startseite auf <i>zuletzt besuchte Seite</i> stehen und das Logo trotzdem immer zur Zeitleiste führen.</p>
         </div>
         <div id="h_p_defaultVDRuuid" class="help-param">
            <h5>Standard-VDR</h5>
            <p>Der VDR, der beim Öffnen der Weboberfläche oben rechts ausgewählt ist – auf ihm wird umgeschaltet und
            abgespielt. Ohne Angabe ist es der erste VDR der Liste. Die Auswahl oben rechts kann jederzeit geändert werden.</p>
         </div>
         <div id="h_p_quickTimes" class="help-param">
            <h5>Schnellzeiten</h5>
            <p>Eigene Zeitpunkte und Suchen für die Knöpfe in <a href="#help?t=now">Programm</a>, Magazin und Zeitleiste,
            eine pro Zeile im Format <code>Bezeichnung=Wert</code>:</p>
            <ul>
               <li><code>Primetime=20:15</code> – eine Uhrzeit; im Magazin und in der Zeitleiste wird sie als Linie
                   eingezeichnet, mit <code>!</code> davor (<code>Spät=!23:00</code>) ohne Linie.</li>
               <li><code>Jetzt=@Now</code>, <code>Danach=@Next</code> – die laufenden bzw. nachfolgenden Sendungen.</li>
               <li><code>Tipps=@Name</code> – das Ergebnis der gespeicherten Suche <i>Name</i>.</li>
            </ul>
         </div>
         <div id="h_p_maxListEntries" class="help-param">
            <h5>Max. Einträge</h5>
            <p>Wie viele Einträge höchstens auf einmal vom Server geladen werden, z.B. bei der Suche, der Trefferliste eines
            Suchtimers, den Wiederholungen einer Sendung und in den Timerlisten. Standard: 100.</p>
         </div>
         <div id="h_p_constabelLoginPath" class="help-param">
            <h5>Constabel-Login</h5>
            <p>Der persönliche Login-Link von <a href="https://www.eplists.de" target="_blank" rel="noopener">eplists.de</a>
            (zu finden im eigenen Konto dort). Damit kann die Episodenliste einer Serie aus der Detailansicht heraus direkt bei
            eplists.de bearbeitet werden, siehe <a href="#help?t=constabel">Constabel Episodenliste</a>.</p>
         </div>
         <div id="h_p_namingMode" class="help-param">
            <h5>Dateinamen von Timern und Suchtimern</h5>
            <p>Die Vorgabe für die Ermittlung des Dateinamens neuer Timer bzw. Suchtimer, getrennt nach Serien und
            Filmen / sonstigen Sendungen. Beim Anlegen eines Timers kann der Modus geändert werden. Die Modi sind unter
            <a href="#help?t=sTNameMode">Ermittlung des Dateinamens</a> beschrieben; beim Modus <i>Template</i> erscheint
            ein Feld für das Template.</p>
         </div>
         <div id="h_p_chFormat" class="help-param">
            <h5>bevorzugtes Sendeformat</h5>
            <p>Vorgabe für neue Suchtimer: läuft eine Sendung auf einem SD- und einem HD-Sender, bestimmt die Reihenfolge
            (z.B. <i>HD,SD</i>), welche aufgenommen wird.</p>
         </div>
         <div id="h_p_timerDefaultVDRuuid" class="help-param">
            <h5>VDR für neue Timer</h5>
            <p>Der VDR, der neue Timer aufnimmt. Bei <i>Auto</i> beauftragt epgd einen gerade freien VDR.</p>
         </div>
         <div id="h_p_timerDefaultPriority" class="help-param">
            <h5>Priorität für neue Timer und Suchtimer</h5>
            <p>Die Vorgabe (0-99) beim Anlegen, sie kann im Dialog geändert werden. Bestehende Timer und Suchtimer bleiben
            unverändert. Leer bedeutet, dass die Standard-Priorität des aufnehmenden VDR gilt.
            Wird sie bei einem bereits übernommenen Timer geleert, behält er seinen Wert.</p>
         </div>
         <div id="h_p_timerDefaultLifetime" class="help-param">
            <h5>Lebensdauer für neue Timer und Suchtimer</h5>
            <p>Die Vorgabe in Tagen (0-99) beim Anlegen, sie kann im Dialog geändert werden. Solange die Lebensdauer nicht
            abgelaufen ist, löscht der VDR die Aufnahme bei Platzmangel nicht; <i>99</i> bedeutet nie löschen, <i>0</i>, dass sie
            bei Platzmangel sofort gelöscht werden darf.
            Leer bedeutet, dass die Standard-Lebensdauer des aufnehmenden VDR gilt.
            Wird sie bei einem bereits übernommenen Timer geleert, behält er seinen Wert.</p>
         </div>
         <div id="h_p_mailReceiver" class="help-param">
            <h5>E-Mail und Benachrichtigungen</h5>
            <p>An diese Adresse schickt epgd Mails zu den Meldungen der gewählten Arten (Information, Warnung, Fehler,
            fataler Fehler) – z.B. zu Suchtimer-Aktionen und Timerkonflikten. Gesendet wird über das unter
            <i>System</i> eingestellte Mail-Skript. <i>Test</i> schickt eine Testmail an die eingegebene Adresse.</p>
         </div>
         <div id="h_p_searchAdv" class="help-param">
            <h5>Suchoptionen standardmäßig anzeigen</h5>
            <p>Die erweiterten Optionen der <a href="#help?t=search">Suche</a> sind beim ersten Aufruf aufgeklappt.
            Danach merkt sich der Browser, ob sie zuletzt auf- oder zugeklappt waren.</p>
         </div>
         <div id="h_p_recordSubFolderSort" class="help-param">
            <h5>Sortierung der Unterordner</h5>
            <p>Vorgabe für die Sortierung der <a href="#help?t=records">Aufnahmen</a>, solange im Browser keine andere
            Sortierung gewählt wurde.</p>
         </div>
         <div id="h_p_startWithSched" class="help-param">
            <h5>EPG Menü startet mit Schedule</h5>
            <p>Das Programm-Menü von epg2vdr am OSD des VDR startet mit dem Programm des aktuellen Kanals statt mit
            der Übersicht <i>Was läuft jetzt</i>.</p>
         </div>
         <div id="h_p_osdTimerNotify" class="help-param">
            <h5>Info bei Timer-Übernahme</h5>
            <p>Der VDR zeigt am OSD eine kurze Meldung, wenn er einen Timer-Auftrag aus der Weboberfläche bzw. von einem
            Suchtimer ausgeführt hat (Timer angelegt, geändert oder gelöscht). Ist der Login eingeschaltet, gilt die
            Einstellung des Benutzers, mit dem epg2vdr angemeldet ist.</p>
         </div>
         <h4>System im Einzelnen</h4>
         <div id="h_p_needLogin" class="help-param">
            <h5>Login erforderlich</h5>
            <p>Die Weboberfläche ist nur nach Anmeldung nutzbar, jeder Benutzer hat dann eigene Profil-Einstellungen und die
            im Tab <i>Benutzer</i> vergebenen Rechte. Einschalten lässt sich der Login nur, wenn es einen aktiven Benutzer
            gibt – sonst würde man sich aussperren. Nach dem Speichern lädt die Seite neu.</p>
            <p><b>Wichtig:</b> Ist die Weboberfläche von außen erreichbar (Portweiterleitung, Reverse-Proxy o.ä.), muss der
            Login eingeschaltet sein. Ohne ihn hat jeder, der den Port erreicht, vollen Zugriff auf Timer, Aufnahmen und alle
            Einstellungen. Den Zugriff von außen außerdem nur verschlüsselt (https) oder besser per VPN erlauben. Die
            Einstellungen im Tab <i>System</i> kann bei eingeschaltetem Login nur ändern, wer das Recht dazu hat.</p>
            <p><b>Admin:</b> Benutzer und Rechte, die Login-Pflicht, die Skripte und die Verzeichnisse (Cache, HLS, Logos) kann
            nur ein Benutzer mit dem Admin-Recht ändern, auch wenn kein Login erforderlich ist (dann über <i>Als Admin
            anmelden</i>). Den ersten Admin legt auf dem Rechner des epghttpd der Befehl
            <code>epghttpd -A &lt;Benutzer&gt;</code> an: Einen vorhandenen Benutzer erweitert er um das Admin-Recht, einen neuen
            legt er mit allen Rechten an. Danach neu anmelden. Der letzte aktive Admin lässt sich nicht entfernen.</p>
         </div>
         <div id="h_p_updateAt" class="help-param">
            <h5>Uhrzeit und Abstand der EPG-Updates</h5>
            <p>Um die <i>Uhrzeit</i> (z.B. <code>1:00</code>) startet epgd täglich den EPG-Update-Lauf. Ist der <i>Abstand</i>
            kleiner als 24 Stunden, folgen von da an weitere Läufe, bei 12 also um 1:00 und 13:00 Uhr. Ohne Uhrzeit läuft das
            Update nur nach dem Abstand, gerechnet ab dem Start des epgd bzw. dem Ende des letzten Laufs. Eine Änderung gilt sofort.</p>
         </div>
         <div id="h_p_checkInitial" class="help-param">
            <h5>EPG-Update gleich nach dem Start</h5>
            <p>Startet den EPG-Update-Lauf kurz nach dem Start des epgd. Ausgeschaltet wartet epgd auf den nächsten
            geplanten Lauf – außer die Datenbank enthält noch kein externes EPG oder die Kanalzuordnung wurde geändert.</p>
         </div>
         <div id="h_p_daysInAdvance" class="help-param">
            <h5>EPG laden für die nächsten Tage</h5>
            <p>Für wie viele Tage im Voraus epgd die Daten bei den EPG-Quellen lädt. Wie weit sie tatsächlich reichen, hängt von
            der jeweiligen Quelle ab.</p>
         </div>
         <div id="h_p_daysToUpdate" class="help-param">
            <h5>Bereits geladene Tage erneut prüfen</h5>
            <p>Für so viele Tage prüft das Plugin epgdata bei jedem Lauf, ob es neuere Daten gibt. Spätere, schon geladene Tage
            werden übersprungen. Auf die anderen EPG-Quellen hat der Wert keinen Einfluss.</p>
         </div>
         <div id="h_p_xmlStoreToFs" class="help-param">
            <h5>Geladene XML-Daten ablegen</h5>
            <p>Die Plugins tvm und epgdata legen die geladenen Daten zusätzlich als XML-Dateien im Cache-Verzeichnis ab,
            nur zur Fehlersuche nötig.</p>
         </div>
         <div id="h_p_updateThreshold" class="help-param">
            <h5>EPG abgleichen ab … Änderungen</h5>
            <p>Die VDRs melden laufend das EPG der Sender (DVB). Sind mehr als so viele Sendungen geändert, gleicht epgd sie
            zwischen den Update-Läufen mit dem externen EPG ab. Kleinere Werte gleichen öfter ab und erzeugen mehr Last.</p>
         </div>
         <div id="h_p_getEpgImages" class="help-param">
            <h5>Bilder zum EPG</h5>
            <p>Lädt die Bilder der EPG-Quellen in die Datenbank, höchstens die eingestellte Zahl je Sendung. Das Plugin sngtv lädt Bilder
            nur, wenn sie zusätzlich in der <code>epgd.conf</code> eingeschaltet sind (<code>sngtv.images = 1</code>). Eine Änderung
            gilt ab dem nächsten EPG-Update.</p>
         </div>
         <div id="h_p_series" class="help-param">
            <h5>Serien (eplists)</h5>
            <p>Mit den Episodenlisten ergänzt epgd bei Serien Staffel und Folge. <i>Server</i> und <i>Port</i> müssen normalerweise
            nicht geändert werden, die <i>eMail-Adresse</i> wird bei der Anmeldung an den Server übermittelt. Die Ablage als
            Dateien dient nur zur Kontrolle.</p>
         </div>
         <div id="h_p_scrap" class="help-param">
            <h5>Scraper</h5>
            <p>Lädt zu Serien und Filmen Beschreibungen, Schauspieler und Bilder von TheTVDB und TheMovieDB, getrennt schaltbar für
            die Sendungen im EPG und die Aufnahmen. Ein eigener <i>API-Schlüssel</i> für TheMovieDB ist nicht nötig.</p>
         </div>
         <div id="h_p_netDevice" class="help-param">
            <h5>Netzwerkschnittstelle</h5>
            <p>Über diese Schnittstelle des epgd-Hosts werden VDRs aufgeweckt (Wake-on-LAN), ihre Adresse steht in den Links der
            Mails. Die in der Übersicht der VDRs angezeigte Adresse des epgd ändert sich erst nach seinem Neustart.</p>
         </div>
         <div id="h_p_eventTime" class="help-param">
            <h5>EPG-Daten vorhanden ab / bis</h5>
            <p>Nur Anzeige: der Zeitraum, den der letzte EPG-Update-Lauf in der Datenbank abgedeckt hat. Sendungen, die seit mehr
            als 6 Stunden zu Ende sind, löscht jeder Lauf. Das Ende ergibt sich aus den <i>nächsten Tagen</i>, für die EPG
            geladen wird – einzelne Quellen können kürzer reichen.</p>
         </div>
         <div id="h_p_manualTimer2Done" class="help-param">
            <h5>Manuelle Timer in die Auftragshistorie übernehmen</h5>
            <p>In der Weboberfläche zu einer Sendung angelegte Timer werden in die <i>Auftragshistorie</i> eingetragen.
            Suchtimer, die Wiederholungen vermeiden, erkennen die Sendung damit als bereits aufgenommen.</p>
         </div>
         <div id="h_p_timerJobFailedHistory" class="help-param">
            <h5>Fehlgeschlagene Timeraufträge aufbewahren</h5>
            <p>Nach wie vielen Tagen epgd fehlgeschlagene Timeraufträge (z.B. ein VDR war nicht erreichbar) löscht.</p>
         </div>
         <div id="h_p_timerWakeupHours" class="help-param">
            <h5>VDR zur Übernahme von Timern wecken</h5>
            <p>Hat ein VDR einen Timer noch nicht übernommen, weckt ihn epgd per Wake-on-LAN so viele Stunden vor Timerbeginn,
            wie hier angegeben. Mit <i>0</i> ist das Wecken abgeschaltet.</p>
            <p>Der Wert gilt für alle Benutzer und für alle Timer und Suchtimer, die keinen eigenen Wert haben
            (siehe <a href="#help?t=sTWakeup">Wecken</a>).</p>
         </div>
         <div id="h_p_messageHistory" class="help-param">
            <h5>Meldungen aufbewahren</h5>
            <p>Nach wie vielen Tagen epgd die Meldungen (Timer › Meldungen) löscht; 0 behält sie unbegrenzt.</p>
         </div>
         <div id="h_p_recCompleteMinPct" class="help-param">
            <h5>Aufnahme gilt als vollständig ab (%)</h5>
            <p>Am Ende einer Aufnahme vergleicht epg2vdr die aufgenommene Länge mit der Länge des Timers. Ist weniger als
            dieser Anteil aufgenommen (z.B. nach einem Empfangsabbruch), gilt die Aufnahme als fehlgeschlagen und wird in der
            Auftragshistorie so markiert – Suchtimer können die Sendung dann erneut aufnehmen. Für Timer mit VPS gilt der
            eigene, meist niedrigere Wert, da VPS-Aufnahmen oft kürzer als der Timer sind. Standard: 98 bzw. 90 %.</p>
         </div>
         <div id="h_p_recCheckLateManualTimer" class="help-param">
            <h5>Länge verspätet gestarteter manueller Timer</h5>
            <p>Eingeschaltet (Standard) wird auch bei einem manuellen Timer, der erst nach seinem Beginn angelegt wurde (die
            Sendung lief schon), die Länge ab Timerbeginn geprüft – die Aufnahme gilt dann meist als unvollständig.
            Ausgeschaltet zählt bei solchen Timern nur die Zeit ab dem Aufnahmestart.</p>
         </div>
         <div id="h_p_recMaxInterruption" class="help-param">
            <h5>Tolerierte Unterbrechung einer Aufnahme</h5>
            <p>Wird der VDR während einer Aufnahme beendet (oder stürzt er ab) und setzt sie nach dem Neustart fort, fehlt
            ein Stück. Ist die Lücke länger als diese Zeit in Sekunden, gilt die Aufnahme als fehlgeschlagen, auch wenn sie
            insgesamt lang genug ist – Suchtimer können die Sendung dann erneut aufnehmen. Bei einer kürzeren Lücke
            entscheidet nur der aufgenommene Anteil. Mit 0 wird keine Lücke von einer Sekunde oder mehr toleriert.
            Standard: 60. Benötigt epg2vdr ab Version 1.2.36.</p>
         </div>
         <div id="h_p_logo" class="help-param">
            <h5>Kanallogos</h5>
            <p>Die Logos liegen im angegebenen <i>Verzeichnis</i> auf dem epgd-Host (absoluter Pfad), ohne Angabe im
            Verzeichnis <code>channellogos</code> der Weboberfläche. Der Dateiname ist der
            Kanalname, bzw. mit <i>über die Kanal-ID</i> die Kanal-ID (z.B. <code>s19.2e-1-1019-10301.png</code>), in Klein-
            oder – eingeschaltet – Großbuchstaben, dazu die <i>Dateiendung</i> (Standard <code>png</code>; bei <code>svg</code>
            wird ersatzweise auch <code>png</code> gesucht). <i>Kanalname neben dem Logo</i> zeigt zusätzlich den Namen an.
            Unter <i>Kanäle</i> zeigt ein Klick auf ein Logo, wie es gesucht wird.</p>
         </div>
         <div id="h_p_cachePath" class="help-param">
            <h5>Cache-Verzeichnis und Verzeichnis für Browser-Streams</h5>
            <p>Absolute Pfade auf dem epgd-Host, fehlt das Verzeichnis wird es angelegt (das übergeordnete muss existieren).
            Im <i>Cache-Verzeichnis</i> legen epgd und seine Plugins heruntergeladene Dateien ab. Leer gilt <code>CachePath</code>
            der <code>epgd.conf</code> (Standard <code>/var/cache/epgd</code>). Vorhandene Dateien werden bei einer Änderung
            nicht verschoben. Im <i>Verzeichnis für Browser-Streams</i> liegen die Segmente laufender Aufnahmen und des
            Live-TV (Standard <code>/var/tmp/epghttpd-hls</code>), sie werden nach dem Abspielen gelöscht. Eine Änderung gilt
            ab dem nächsten Stream.</p>
         </div>
         <div id="h_p_mailScript" class="help-param">
            <h5>Skript für den Mailversand</h5>
            <p>Das Programm, über das epgd Mails verschickt (Standard: <code>epgd-sendmail</code> im bin-Verzeichnis
            des epgd). Es muss auf dem epgd-Host den Mailversand erledigen können.</p>
         </div>
         <div id="h_p_vdrStartScript" class="help-param">
            <h5>Skript zum Starten eines VDR</h5>
            <p>Für VDRs, deren Rechner immer läuft, VDR selbst aber nur bei Bedarf gestartet wird. Ist der Host erreichbar und
            nur der SVDRP-Port zu, ruft <b>VDR starten</b> (Übersicht und Einstellungen › VDRs) dieses Programm mit Name, IP
            und UUID des VDR auf; die Ausgabe wird angezeigt, ein Exit-Code ungleich 0 gilt als Fehler. Mitgeliefert wird
            <code>epgd-startvdr</code> im bin-Verzeichnis des epgd, es startet per ssh als root <code>systemctl start vdr</code>
            (dafür muss sich der Benutzer von epghttpd per Schlüssel auf dem VDR-Host anmelden können). Leer = aus.</p>
         </div>
         <div id="h_p_eloquence" class="help-param">
            <h5>Log-Ausgaben</h5>
            <p>Welche Arten von Meldungen epgd und epghttpd ins Log (syslog/journal) schreiben. Für die Fehlersuche
            können weitere Stufen zugeschaltet werden, im Normalbetrieb genügen <i>Error</i>, <i>Warning</i> und <i>Info</i>.</p>
         </div>
         <p>Die Einstellungen für Live-TV und Aufnahmen im Browser stehen unter <a href="#help?t=streamSettings">Streaming im Browser › Einstellungen</a>.</p>`
   },
   {
      id: 'merge', title: 'EPG Merge',
      html: `
         <p>Der epgd führt für die <b>nächsten 72 Stunden</b> die Sendungen aus dem DVB-Stream mit denen der externen
         Anbieter (Plugins, z. B. tvm) zusammen. Der <b>DVB-Stream ist die Hauptquelle</b>; er wird durch die externen
         EPG-Daten und die Seriendaten von constabel.net (eplists.de) angereichert.</p>
         <ul>
            <li>Lassen sich zwei Sendungen zusammenführen, werden vom DVB-Stream nur <b>Startzeit, Dauer und VPS-Kennung</b>
                übernommen, alles andere (Texte, Bilder, Bewertungen …) kommt vom externen Anbieter.</li>
            <li>Zusammengeführt werden Sendungen mit bis zu <b>20 Minuten</b> Abweichung der Startzeit, abhängig von Titel
                und Dauer.</li>
            <li>Lassen sich DVB- und externe Sendung nicht zusammenführen (z. B. bei kurzfristigen Programmänderungen),
                wird die <b>DVB-Sendung</b> angezeigt – so erscheinen keine falschen Sendungen.</li>
            <li>Durch das Zusammenführen stehen auch die vom DVB-Stream gelieferten Komponenten (Bildformat, Tonspuren …)
                zur Verfügung – allerdings nur für DVB- und zusammengeführte Sendungen, nicht für Sendungen, die nur vom
                externen Anbieter kommen (z. B. weiter als 72 Stunden in der Zukunft).</li>
         </ul>
         <h4>Rolle eines Anbieters je Kanal (channelmap.conf)</h4>
         <p>Das Verhalten wird in der <i>channelmap.conf</i> (oder unter <i>Einstellungen › Kanäle</i>) über den <b>merge</b>-Wert jeder Zeile festgelegt. Er bestimmt
         die Rolle des Anbieters auf diesem Kanal – er ist kein Kürzel für einen Anbieter, jeder Anbieter kann auf jedem
         Kanal jede Rolle haben.</p>
         <table class="help-table">
            <tr><th>merge</th><th>Rolle</th></tr>
            <tr><td>0</td><td>kein Abgleich mit dem DVB-Stream für diesen Kanal</td></tr>
            <tr><td>1</td><td>führender Anbieter (Standard) – seine Sendungen werden mit dem DVB-Stream zusammengeführt</td></tr>
            <tr><td>2</td><td>Rückfall – wird im Hintergrund gehalten und verwendet, wenn der führende Anbieter schlechtere
                              Daten liefert (keine passende Sendung, kein Bild …)</td></tr>
            <tr><td>3</td><td>wie 2, zusätzlich ersetzen die <b>Bilder</b> dieses Anbieters die Bilder der passenden Sendung des
                              führenden Anbieters (gleicher Kanal, Start ±60 Sekunden, ähnliche Dauer) – die Texte bleiben
                              vom führenden Anbieter</td></tr>
         </table>
         <p>Beispiel – Texte von tvm, Bilder von einem zweiten Anbieter:</p>
         <pre>tvm:1     = S19.2E-1-1019-10301   // merge 1 (Standard)
xyz:373:3 = S19.2E-1-1019-10301   // Rückfall + Bilder</pre>
         <p>Eine Änderung des merge-Werts lädt die Sendungen dieses Anbieters für den Kanal neu.</p>
         <h4>Anzeige in der Detailansicht</h4>
         <ul>
            <li><b>Quelle DVB/TVM</b> – zusammengeführte Sendung: Zeiten vom DVB-Stream, Texte vom Anbieter TVM
                (nur <b>DVB</b> bzw. nur <b>TVM</b>, wenn die Sendung aus einer einzigen Quelle stammt).</li>
            <li><b>Bild …</b> – von welchem Anbieter das Bild stammt; bei merge 3 kann das ein anderer sein als der der Texte.</li>
         </ul>`
   },
   {
      id: 'about', title: 'Über',
      html: `
         <h4>Programmierung</h4>
         <p>Backend (epg daemon, http daemon): Jörg Wendel<br>
         SQL/Procedures: Christian Kaiser<br>
         Frontend (Web): Jörg Wendel, ursprüngliche Version: Dirk Hermes<br>
         VDR-Plugin epg2vdr: Jörg Wendel<br>
         VDR-Plugin scraper2vdr: Stefan Braun</p>
         <p>Die Weboberfläche verwendet <a href="https://jquery.com" target="_blank" rel="noopener">jQuery</a> (MIT-Lizenz).</p>
         <details class="help-file" data-src="/HISTORY.h"><summary>Historie</summary><pre></pre></details>
         <details class="help-file" data-src="/TODO"><summary>ToDo's</summary><pre></pre></details>`
   }
];
