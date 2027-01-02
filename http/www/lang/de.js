export default {
    oClock: "Uhr",
    minutes: "min",
    save: "speichern",
    copy: "kopieren",
    apply: "übernehmen",
    close: "schließen",
    yes: "ja",
    no: "nein",
    //open: 'öffnen',
    edit: "bearbeiten",
    cancel: "abbrechen",
    del: "löschen",
    test: "testen",
    reload: "neu laden",
    advanced: "erweitert",
    markAll: "alle markieren",
    markNone: "keinen markieren",
    markNone: "Auswahl aufheben",
    markGroup: "Gruppe auswählen …",
    filterAll: "alle",
    editDone: "fertig",
    confirmDelete: "Willst du wirklich löschen?",
    dataSaved: "Daten wurden gespeichert",
    dataDeleted: "Daten wurden gelöscht",
    dataSend: "Daten wurden gesendet",
    channel: "Kanal",
    date: "Datum",
    entries: " Einträge",
    pager: {
        page: "Seite",
        first: "erste Seite",
        prev: "vorherige Seite",
        next: "nächste Seite",
        last: "letzte Seite"
    },
    error: {
        common: "Es ist ein allgemeiner Fehler aufgetreten",
        serverNotResponse: "Der Server konnte nicht erreicht werden!",
        notImplemented: "Dieses Feature ist zur Zeit noch nicht implementiert",
        forbidden: "Zugriff verweigert!",
        noData: "Für diese Anfrage konnten keine Daten ermittelt werden!",
        emptyField: "Bitte fülle das Feld $field$ aus!",
        invalid: "Der eingegebene Wert ist ungültig!"
    },
    menu: {
        overview: "Übersicht",
        now: "Programm",
        magazine: "Magazin",
        timeline: "Zeitleiste",
        timer: "Timer",
        records: "Aufnahmen",
        search: "Suche",
        options: "Einstellungen",
        help: "Hilfe"
    },
    pages: {
        timer: {
            timerList: "Timer",
            searchTimerList: "Suchtimer",
            timersDone: "kürzliche Aufträge",
            timerListDone: "Auftragshistorie",
            timerJobList: "asynchrone Aufträge",
            messageList: "Meldungen"
        },
        timerList: {
            empty: "Keine Timer vorhanden!",
            startTime: "Anfang",
            endTime: "Ende",
            folder: "Verzeichnis",
            file: "Dateiname",
            recordTime: "Aufnahmezeit",
            historyLoaded: "$1 von $2 geladen",
            historyLoadAll: "Alle laden",
            historySearch: "Suche: $1",
            historySearchClear: "Suche aufheben",
            historySearchHint: "Enter sucht in der gesamten Historie",
            deleteDone: "Auch den Eintrag in der Auftragshistorie löschen",
            deleteDoneHint: "Ohne Haken bleibt der Eintrag als 'gelöscht' in der Auftragshistorie, Suchtimer legen für diese Sendung (auch zu anderen Terminen) keinen neuen Timer mehr an. "
                + "Mit Haken wird der Eintrag entfernt, ein Suchtimer darf die Sendung später wieder einplanen.",
            deleteSearchTimer: "Suchtimer '$1' löschen?",
            deleteSearchTimerNoTimers: "Über diesen Suchtimer sind keine anstehenden Timer angelegt.",
            deleteSearchTimerAll: "Auch die über ihn angelegten Timer löschen ($1)",
            deleteSearchTimerHint: "Laufende Timer sind nicht vorausgewählt, ihr Löschen beendet die Aufnahme. Nicht gewählte Timer bleiben erhalten.",
            running: "läuft",
            testHideDone: "Testen: nur Treffer, für die ein Timer angelegt würde",
            testHideDoneHint: "Berücksichtigt wie der Suchtimer die Auftragshistorie und die Wiederholungsprüfung: bereits aufgenommene/geplante Sendungen und ihre Wiederholungen werden ausgeblendet, "
                + "Sendungen mit vorhandenem Timer bleiben sichtbar. Ohne Haken werden alle Treffer der Suche gezeigt.",
            lifetime: "Lebenszeit",
            prio: "Priorität",
            inactive: "Inaktiv",
            timerInactive: "deaktiviert",
            newTimer: "Neuen Timer anlegen",
            namingMode: "Ermittlung des Dateinamens",
            namingModes: ["VDR", "Auto", "Constable", "Serie", "Kategorisiert", "Usermode", "Template"],
            template: 'Template',
            templateFields: {
                "%title%": ": Titel (EPG)",
                "%shorttext%": ": Untertitel (EPG)",
                "%starttime%": ": Startzeit (EPG)",
                "%year%": ": Jahr (EPG)",
                "%category%": ": Kategorie (EPG)",
                "%episodname%": ": Titel der Serie (constabel)",
                "%shortname%": ": Kurz-Titel der Serie (constabel, optional)",
                "%partname%": ": Name der Folge (constabel)",
                "%season%": ": Staffel (constabel)",
                "%part%": ": Teil der Staffel (constabel)",
                "%number%": ": Nummer über alle Staffeln (constabel)",
                "%extracol1%": ": Zusätzliche Angaben z.B. bei Tatort die Ermittler (constabel, optional)",
                "%extracol2%": ": ... z.B. bei Tatort der Ort (constabel, optional)",
                "%extracol3%": ": ... z.B. bei Tatort der Sender (constabel, optional)"
            },
            episode: "Serientitel",
            episodepartname: "Folge",
            noEpgMatch: 'Ignoriere fehlende EPG Info (außer Folge)',
            noRepeat: "Wiederholungen vermeiden",
            searchTimerReload: "Suchtimer updaten",
            chInclude: "Auf Kanäle einschränken",
            chExclude: "Kanäle ausschließen",
            chRange: "Kanal von/bis",
            nextDays: "innerhalb der nächsten $field$ Tage",
            confirmSaveBigResult: "Die Suche ergibt $cnt$ Treffer, trotzdem speichern?",
            timerStates: {
                'D': 'gelöscht',
                'E': 'Fehler',
                'F': 'Aufnahme erfolgreich',
                'P': 'wartet auf Start',
                'R': 'nimmt gerade auf...',
                'U': 'unbekannt'
            },
            timerActions: {
                // 'A': 'VDR und EPGD sind synchron',
                'C': 'Timer wurde erstellt und muss noch von einem VDR übernommen werden',
                'D': 'Timer wurde gelöscht und muss noch im VDR gelöscht werden',
                'F': 'Zuweisung Timer an VDR fehlgeschlagen',
                'M': 'Timer wurde verändert und muss noch vom VDR verarbeitet werden',
                'J': 'Sendezeit hat sich geändert, Timer wurde angepasst und muss noch vom VDR übernommen werden',
                'T': 'Sendung nicht mehr im EPG, Timer wurde verworfen und muss noch im VDR gelöscht werden'
            },
            doneStates: {
                'f': 'Timer konnte nicht erstellt werden',
                'C': 'Timer bereits erstellt',
                'D': 'Timer gelöscht',
                'F': 'Aufnahme fehlgeschlagen',
                'Q': 'Timer in Vorbereitung',
                'R': 'Aufnahme fertig',
                'J': 'Timer abgelehnt'
            },
            doneInfoDefault: {
                'J': 'Sendung nicht mehr im EPG'
            },
            conflictHead: 'Konflikt $1 auf VDR $2 am $3',
            messageStates: {
                'N': 'Neu',
                'R': 'gelesen'
            },
            messageTypes: {
                'I': 'Information',
                'W': 'Warnung',
                'E': 'Fehler',
                'F': 'Fataler Fehler'
            },
            chFormat: "bevorzugtes Sendeformat"
            //channelModes: ["SD", "HD", "3D", "HD,SD", "SD,HD", "3D,HD,SD", "SD,HD,3D"]
        },
        eventDetail: {
            record: "Aufnehmen",
            repeat: "Wiederholungen",
            recordingExists: 'Aufnahme vorhanden',
            alreadyRecorded: 'bereits aufgezeichnet',
            plannedOther: 'Timer für eine andere Ausstrahlung geplant',
            markRecorded: 'Als bereits aufgezeichnet markieren',
            markedRecorded: 'Als bereits aufgezeichnet markiert',
            markRecordedConfirm: '„$1“ als bereits aufgezeichnet markieren? Suchtimer nehmen die Sendung dann nicht mehr auf.',
            ch_switch: "umschalten",
            play: "abspielen",
            eventNext: "nachfolgend",
            eventPrev: "vorher",
            mergeSrc: 'Quelle ',
            imageSrc: 'Bild ',
            genre: 'Genre',
            category: 'Kategorie',
            country: 'Land',
            year: 'Jahr',
            season: 'Staffel',
            part: 'Folgen Nummer',
            number: 'Folge Insgesamt',
            scrapperSerieInfo: 'Serieninformation',
            addConstableLink: 'Link erzeugen',
            loginConstable: 'Login',
            title: 'Titel',
            original_title: 'Originaltitel',
            runtime: 'Laufzeit',
            lang: 'Sprache',
            release_date: 'Erscheinungsdatum',
            network: 'Netzwerk',
            seriesstatus: 'Status',
            gueststars: 'Gäste',
            homepage: 'Webseite',
            popularity: 'Beliebtheit',
            vote_average: '&oslash; Bewertung',
            extInfo: {
                director: "Regie",
                camera: "Kamera",
                screenplay: "Drehbuch",
                producer: "Produktion",
                music: "Musik",
                moderator: "Moderator",
                commentator: "Kommentator",
                guest: "Gäste",
                info: "Info",
                other: "Sonstige"
            }
        },
        options:{
            editChannels: "Kanäle bearbeiten"
        },
        editChannels: {
            menu: {
                referenceList: "Referenzliste",
                insertAsText: "als Text einfügen",
                applyChannelSort: "Kanalsortierung übernehmen"
            },
            checkWeb: "Kanal in Webansicht anzeigen"
        },
        editUser: {
            user: "Benutzer",
            add: "neu anlegen",
            active: "Aktiv",
            inActive: "Inaktiv",
            rights: {
                label: "Rechte",
                umConfig: "Konfiguration lesen",
                umConfigEdit: "Konfiguration ändern",
                umAdmin: "Admin (Benutzer, Rechte, kritische Einstellungen)",
                umTimer: "Timer lesen",
                umTimerEdit: "Timer bearbeiten",
                umSearchTimer: "Suchtimer lesen",
                umSearchTimerEdit: "Suchtimer bearbeiten",
                umFsk: "FSK",
                umRecordings: "Aufnahmen lesen",
                umRecordingsEdit: "Aufnahmen editieren"
            }
        },
        search: {
            search: 'suchen',
            searchName: 'Name',
            searchExpression: "Suchausdruck",
            caseSensitive: "Klein-/Großschreibung",
            searchModes: ["exakte Übereinstimmung", "regulärer Ausdruck", "Muster", "enthalten in", "PCRE Ausdruck"],
            searchFields: ["Titel", "Kurztext", "Beschreibung", "Darsteller"],
            repeatFields: ["Titel", "Kurztext"],
            empty: "Leider nichts gefunden.",
            matchdensity: "Treffergenauigkeit"
        },
        login: {
            label: 'Login',
            userName: 'Benutzername',
            password: 'Passwort',
            loggedAlwaysIn: 'angemeldet bleiben',
            logout: 'Abmelden',
            error: 'Fehler beim Anmelden!',
            logoutMessage: 'Du wurdest abgemeldet!',
            needLogin: 'Login erforderlich',
            adminLogin: 'Als Admin anmelden',
            noAdmin: 'Der Benutzer hat kein Admin-Recht!'
        },
        admin: {
            label: 'Admin',
            needed: 'Benutzer, Rechte, Login-Pflicht, Skripte und Verzeichnisse kann nur ein Admin ändern.',
            howTo: 'Das Admin-Recht vergibt ein anderer Admin oder auf dem Rechner des epghttpd der Befehl'
        },
        records: {
            refreshMessage: "Aufnahmelisten werden neu geladen, Seite lädt in $sec$ Sekunden neu",
            notFoundMessage: "Aufnahme nicht gefunden, ggf einmal aktualisieren",
            deleteMessage: "Soll die Aufnahme $src$ wirklich gelöscht werden?",
            similarTimer: "ähnliche Sendung aufnehmen"
        },
        profile: {
            mailReceiver: "eMail",
            sendMessages: "sende Mail bei Systemmeldungen",
            maxListEntries: 'maximal Anzahl Einträge, die auf einmal vom Server geladen werden sollen, z.B. bei Suchen, Suchtimern usw.',
            system: {
                label: "epgd Backend",
                // cards of the settings page with their parameters in display order, all others are shown at the end
                groups: [
                    { label: "EPG-Update", params: ['updateAt', 'updateTime', 'checkInitial', 'daysInAdvance', 'daysToUpdate', 'updateThreshold', 'xmlStoreToFs', 'minEventTime', 'maxEventTime'] },
                    { label: "Bilder zum EPG", params: ['getEpgImages', 'maxImagesPerEvent'] },
                    { label: "Serien (eplists)", params: ['seriesEnabled', 'seriesUrl', 'seriesPort', 'seriesMail', 'seriesStoreToFs'] },
                    { label: "Scraper (TheTVDB, TheMovieDB)", params: ['scrapEpg', 'scrapRecordings', 'scrapMovieDbApiKey'] },
                    { label: "Timer und Aufnahmen", params: ['manualTimer2Done', 'timerJobFailedHistory', 'recCompleteMinPct', 'recCompleteMinPctVps', 'recCheckLateManualTimer', 'recMaxInterruption'] },
                    { label: "Kanallogos", params: ['logoPath', 'logoSuffix', 'logoById', 'logoUpperCase', 'logoShowName', 'channelLogoUrl'] },
                    { label: "Streaming im Browser", params: ['liveStreamUrl', 'streamEncoder', 'streamX264Preset', 'streamMaxHeight', 'hlsPath'] },
                    { label: "Allgemein", params: ['messageHistory', 'mailScript', 'vdrStartScript', 'netDevice', 'cachePath', 'eloquence'] }
                ],
                others: "Sonstiges",
                // titles of the epgd parameters
                params: {
                    updateAt: "Uhrzeit des täglichen EPG-Updates (leer = nur nach Abstand)",
                    updateTime: "Abstand der EPG-Updates (Stunden)",
                    checkInitial: "EPG-Update gleich nach dem Start des epgd",
                    daysInAdvance: "EPG laden für die nächsten (Tage)",
                    daysToUpdate: "Bereits geladene Tage erneut prüfen (Tage, nur epgdata)",
                    xmlStoreToFs: "Geladene XML-Daten als Dateien im Cache-Verzeichnis ablegen (tvm, epgdata)",
                    updateThreshold: "EPG abgleichen ab so vielen Änderungen vom Sender (DVB)",
                    getEpgImages: "Bilder laden",
                    maxImagesPerEvent: "Bilder je Sendung (höchstens)",
                    seriesEnabled: "Episodenlisten verwenden",
                    seriesUrl: "Server der Episodenlisten",
                    seriesPort: "Port des Servers",
                    seriesMail: "eMail-Adresse zur Anmeldung am Server",
                    seriesStoreToFs: "Episodenlisten zusätzlich als Dateien im Cache-Verzeichnis ablegen",
                    scrapEpg: "Informationen zu Sendungen im EPG laden",
                    scrapRecordings: "Informationen zu Aufnahmen laden",
                    scrapMovieDbApiKey: "Eigener API-Schlüssel für TheMovieDB (leer = eingebauter)",
                    netDevice: "Netzwerkschnittstelle des epgd (leer = automatisch)",
                    manualTimer2Done: "Manuelle Timer in die Auftragshistorie übernehmen",
                    timerJobFailedHistory: "Fehlgeschlagene Timeraufträge aufbewahren (Tage)",
                    timerWakeupHours: "VDR zur Übernahme von Timern wecken (Std. vorher, 0 = aus)",
                    messageHistory: "Meldungen aufbewahren (Tage, 0 = unbegrenzt)",
                    recCompleteMinPct: "Aufnahme gilt als vollständig ab (%)",
                    recCompleteMinPctVps: "Aufnahme mit VPS gilt als vollständig ab (%)",
                    recCheckLateManualTimer: "Länge auch bei verspätet gestarteten manuellen Timern ab Timerbeginn prüfen",
                    recMaxInterruption: "Tolerierte Unterbrechung einer Aufnahme durch einen VDR-Neustart (Sekunden)",
                    logoPath: "Verzeichnis der Kanallogos (leer = channellogos der Weboberfläche)",
                    logoSuffix: "Dateiendung der Kanallogos",
                    logoById: "Kanallogos über die Kanal-ID statt den Namen suchen",
                    logoUpperCase: "Dateinamen der Kanallogos in Großbuchstaben",
                    logoShowName: "Kanalname neben dem Logo anzeigen",
                    channelLogoUrl: "Adresse der zentralen Kanallogos (picons)",
                    cachePath: "Cache-Verzeichnis des epgd (leer = CachePath der epgd.conf)",
                    hlsPath: "Verzeichnis für Browser-Streams (leer = /var/tmp/epghttpd-hls)",
                    mailScript: "Skript für den Mailversand",
                    vdrStartScript: "Skript zum Starten eines VDR bei laufendem Host (leer = aus)",
                    liveStreamUrl: "Live-TV im Browser: Stream-URL von streamdev-server (z.B. http://vdr:3000/TS/, leer = aus)",
                    streamEncoder: "Browser-Streams umkodieren mit",
                    streamX264Preset: "x264-Preset (schneller = weniger CPU-Last, höhere Bitrate)",
                    streamMaxHeight: "Browser-Streams verkleinern auf",
                    eloquence: "Log-Ausgaben",
                    minEventTime: "EPG-Daten vorhanden ab",
                    maxEventTime: "EPG-Daten vorhanden bis"
                },
                // shown below a field with an invalid value (else the expression of the backend)
                paramFormats: {
                    liveStreamUrl: "muss mit http:// oder https:// beginnen, z.B. http://vdr:3000/TS/ (leer = aus)",
                    updateAt: "Uhrzeit als hh:mm, z.B. 1:00 (leer = aus)",
                    updateTime: "eine Zahl von 1 bis 199",
                    daysInAdvance: "eine Zahl von 1 bis 30",
                    daysToUpdate: "eine Zahl von 0 bis 30",
                    updateThreshold: "eine Zahl von 1 bis 99999",
                    maxImagesPerEvent: "eine Zahl von 1 bis 10",
                    seriesUrl: "Rechnername ohne http://, z.B. www.eplists.de",
                    seriesPort: "eine Portnummer, z.B. 2006",
                    seriesMail: "höchstens 150 Zeichen, ohne Leerzeichen",
                    scrapMovieDbApiKey: "nur Buchstaben und Ziffern (leer = eingebauter Schlüssel)",
                    netDevice: "Name der Schnittstelle, z.B. eth0 (leer = automatisch)",
                    logoPath: "absoluter Pfad auf dem epgd-Host, höchstens 150 Zeichen (leer = Standard)",
                    logoSuffix: "1 bis 5 Zeichen, z.B. png",
                    channelLogoUrl: "muss mit http:// oder https:// beginnen, dort liegen srp.index und logos/",
                    timerJobFailedHistory: "eine Zahl von 0 bis 999",
                    timerWakeupHours: "eine Zahl von 0 bis 999",
                    messageHistory: "eine Zahl von 0 bis 9999",
                    recCompleteMinPct: "eine Zahl von 0 bis 100",
                    recCompleteMinPctVps: "eine Zahl von 0 bis 100",
                    recMaxInterruption: "eine Zahl von 0 bis 9999",
                    cachePath: "absoluter Pfad auf dem epgd-Host, höchstens 150 Zeichen, nur Buchstaben, Ziffern und . _ + - / (leer = Standard)",
                    hlsPath: "absoluter Pfad auf dem epgd-Host, höchstens 150 Zeichen, nur Buchstaben, Ziffern und . _ + - / (leer = Standard)",
                    mailScript: "höchstens 150 Zeichen",
                    vdrStartScript: "höchstens 150 Zeichen, z.B. /usr/local/bin/epgd-startvdr"
                },
                // labels of the select boxes (values from the backend: data/parameters -> options)
                paramOptions: {
                    streamEncoder: (o, all) => ({
                        auto: 'automatisch (' + (all.includes('vaapi') ? 'GPU per VAAPI' : 'CPU per x264') + ')',
                        vaapi: 'GPU (VAAPI)',
                        x264: 'CPU (x264)'
                    })[o] ?? o,
                    streamX264Preset: {
                        ultrafast: 'ultrafast (am schnellsten)',
                        superfast: 'superfast',
                        veryfast: 'veryfast (Standard)',
                        faster: 'faster',
                        fast: 'fast',
                        medium: 'medium (beste Qualität)'
                    },
                    streamMaxHeight: {
                        0: 'Originalgröße',
                        1080: '1080 Zeilen', 720: '720 Zeilen', 576: '576 Zeilen (SD)',
                        540: '540 Zeilen', 480: '480 Zeilen', 360: '360 Zeilen'
                    }
                }
            },
            vdr: {
                startWithSched:'EPG Menü startet mit Schedule',
                osdTimerNotify:'Info anzeigen, wenn der VDR einen Timer übernommen hat'
            },
            record: {
                subFolderSort: 'Sortierung der Unterordner'
            }
        }
    },
    dateTimePicker: {
        dayNamesShort: ['So', 'Mo', 'Di', 'Mi', 'Do', 'Fr', 'Sa'],
        timeText: 'Sendungsbeginn',
        timeTextBetween: 'zwischen',
        currentText: 'Jetzt'
    }
};
