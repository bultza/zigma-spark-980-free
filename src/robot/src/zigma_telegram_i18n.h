/* Telegram uses the language saved on the robot, independently of the browser. */
static int tg_language(void) {
    const char *code = str(state, "language", "en");
    return !strcmp(code, "es") ? 1 : !strcmp(code, "de") ? 2 : 0;
}

static const char *tg_phrase(const char *english) {
    if (!strcmp(english, "telegram_help") && !tg_language())
        return "/help - Show help\n/status - Robot status and system usage\n/playsong [1-5] - Play a song (random if omitted)\n/getip - Open the local web (same LAN)\n/getlastreport - Last cleaning report and map\n/start2clean [1-3] - Clean (1 Quiet, 2 Normal, 3 Full; default 3)\n/goto x y - Go to map coordinates\n/dock - Return to dock\n/reboot - Restart robot";
    if (!tg_language()) return english;
    static const struct { const char *en, *es, *de; } phrases[] = {
        {"telegram_help", "/help - Mostrar ayuda\n/status - Estado del robot y uso del sistema\n/playsong [1-5] - Reproducir una canción (aleatoria si se omite)\n/getip - Abrir la web local (misma red)\n/getlastreport - Último informe de limpieza y mapa\n/start2clean [1-3] - Limpiar (1 Silencioso, 2 Normal, 3 Máximo; predeterminado 3)\n/goto x y - Ir a coordenadas del mapa\n/dock - Volver a la base\n/reboot - Reiniciar el robot", "/help - Hilfe anzeigen\n/status - Roboterstatus und Systemauslastung\n/playsong [1-5] - Lied abspielen (ohne Nummer zufällig)\n/getip - Lokale Weboberfläche öffnen (gleiches Netzwerk)\n/getlastreport - Letzter Reinigungsbericht und Karte\n/start2clean [1-3] - Reinigen (1 Leise, 2 Normal, 3 Voll; Standard 3)\n/goto x y - Zu Kartenkoordinaten fahren\n/dock - Zur Ladestation zurückkehren\n/reboot - Roboter neu starten"},
        {"Robot reports an error (code %d) after the command.", "El robot informa de un error (código %d) después de la orden.", "Der Roboter meldet nach dem Befehl einen Fehler (Code %d)."},
        {"Song playback failed.", "Falló la reproducción de la canción.", "Die Wiedergabe des Lieds ist fehlgeschlagen."},
        {"Song %d.mp3 is missing or unreadable in the songs folder.", "Falta la canción %d.mp3 o no se puede leer en la carpeta songs.", "Das Lied %d.mp3 fehlt im Ordner songs oder ist nicht lesbar."},
        {"Song %d.mp3 simulated (no audio).", "Canción %d.mp3 simulada (sin audio).", "Lied %d.mp3 simuliert (ohne Ton)."},
        {"Playback requested: %d.mp3", "Reproducción solicitada: %d.mp3", "Wiedergabe angefordert: %d.mp3"},
        {"Song stopped after the 15-minute limit.", "La canción se detuvo al alcanzar el límite de 15 minutos.", "Das Lied wurde nach 15 Minuten gestoppt."},
        {"Usage: /playsong [1-5]", "Uso: /playsong [1-5]", "Verwendung: /playsong [1-5]"},
        {"A song is already playing. Wait until it finishes.", "Ya se está reproduciendo una canción. Espera a que termine.", "Es läuft bereits ein Lied. Warte, bis es beendet ist."},
        {"Random selection unavailable.", "No se puede elegir una canción al azar.", "Die Zufallsauswahl ist nicht verfügbar."},
        {"MP3 player unavailable.", "El reproductor MP3 no está disponible.", "Der MP3-Player ist nicht verfügbar."},
        {"Could not start MP3 player.", "No se pudo iniciar el reproductor MP3.", "Der MP3-Player konnte nicht gestartet werden."},
        {"Robot reported the requested state after dispatch.", "El robot informó del estado solicitado tras enviar la orden.", "Der Roboter meldete nach dem Senden den angeforderten Zustand."},
        {"Robot reported an error after dispatch. Check the web.", "El robot informó de un error tras enviar la orden. Consulta la web.", "Der Roboter meldete nach dem Senden einen Fehler. Prüfe die Weboberfläche."},
        {"Confirmed: robot is charging.", "Confirmado: el robot está cargando.", "Bestätigt: Der Roboter lädt."},
        {"Confirmed: returning to the dock.", "Confirmado: volviendo a la base.", "Bestätigt: Der Roboter kehrt zur Ladestation zurück."},
        {"Confirmed: cleaning in progress.", "Confirmado: limpieza en curso.", "Bestätigt: Die Reinigung läuft."},
        {"No fresh confirmation received within 60 seconds. Check the robot in the web; the command may have worked.", "No se recibió confirmación reciente en 60 segundos. Consulta el robot en la web; puede que la orden se haya ejecutado.", "Innerhalb von 60 Sekunden kam keine aktuelle Bestätigung. Prüfe den Roboter in der Weboberfläche; der Befehl könnte ausgeführt worden sein."},
        {"Local web addresses (same LAN only):", "Direcciones web locales (solo en la misma red):", "Lokale Webadressen (nur im selben Netzwerk):"},
        {"Use /goto x y with integer coordinates from the map.", "Usa /goto x y con coordenadas enteras del mapa.", "Verwende /goto x y mit ganzzahligen Kartenkoordinaten."},
        {"Wait for the map change to finish.", "Espera a que termine el cambio de mapa.", "Warte, bis die Kartenänderung abgeschlossen ist."},
        {"Command simulated.", "Orden simulada.", "Befehl simuliert."},
        {"Navigation unavailable.", "La navegación no está disponible.", "Navigation ist nicht verfügbar."},
        {"Destination rejected or dispatch failed. Check the robot.", "Destino rechazado o fallo al enviar la orden. Comprueba el robot.", "Ziel abgelehnt oder Senden fehlgeschlagen. Prüfe den Roboter."},
        {"Destination requested.", "Destino solicitado.", "Ziel angefordert."},
        {"Use /start2clean [1-3]: 1 Quiet, 2 Normal, 3 Full (default).", "Usa /start2clean [1-3]: 1 Silencioso, 2 Normal, 3 Máximo (predeterminado).", "Verwende /start2clean [1-3]: 1 Leise, 2 Normal, 3 Voll (Standard)."},
        {"This bot controls only this robot. Use /help for commands.", "Este bot solo controla este robot. Usa /help para ver las órdenes.", "Dieser Bot steuert nur diesen Roboter. Verwende /help für Befehle."},
        {"No saved cleaning report yet.", "Aún no hay ningún informe de limpieza guardado.", "Es ist noch kein Reinigungsbericht gespeichert."},
        {"Command refused while a map change is pending.", "Orden rechazada mientras hay un cambio de mapa pendiente.", "Befehl abgelehnt, solange eine Kartenänderung aussteht."},
        {"Reboot control unavailable.", "El control de reinicio no está disponible.", "Neustartsteuerung ist nicht verfügbar."},
        {"Reboot requested. Web access will disconnect.", "Reinicio solicitado. La conexión web se interrumpirá.", "Neustart angefordert. Die Webverbindung wird unterbrochen."},
        {"Reboot already pending.", "Ya hay un reinicio pendiente.", "Ein Neustart steht bereits aus."},
        {"Could not dispatch reboot.", "No se pudo enviar la orden de reinicio.", "Der Neustartbefehl konnte nicht gesendet werden."},
        {"Previous command confirmation superseded by this command.", "Esta orden sustituye la confirmación pendiente de la anterior.", "Dieser Befehl ersetzt die ausstehende Bestätigung des vorherigen Befehls."},
        {"Return to dock requested.", "Regreso a la base solicitado.", "Rückkehr zur Ladestation angefordert."},
        {"Cleaning requested.", "Limpieza solicitada.", "Reinigung angefordert."},
        {"Docking completed · Charging at the dock", "Acoplamiento completado · Cargando en la base", "Andocken abgeschlossen · Laden an der Station"},
        {"Cleaning in progress", "Limpieza en curso", "Reinigung läuft"},
        {"Returning to the dock", "Volviendo a la base", "Rückkehr zur Ladestation"},
        {"At the dock · charging", "En la base · cargando", "An der Ladestation · lädt"},
        {"Charging", "Cargando", "Lädt"},
        {"Cleaning stopped", "Limpieza detenida", "Reinigung gestoppt"},
        {"Battery fully charged", "Batería completamente cargada", "Akku vollständig geladen"},
        {"Telegram test", "Prueba de Telegram", "Telegram-Test"},
        {"unavailable", "no disponible", "nicht verfügbar"},
        {"unknown", "desconocido", "unbekannt"},
        {"NoError", "Sin errores", "Kein Fehler"},
        {"Standby", "En espera", "Bereit"},
        {"AutoClean", "Limpieza automática", "Automatische Reinigung"},
        {"SpotClean", "Limpieza puntual", "Punktreinigung"},
        {"PlanningRect", "Limpieza de área", "Bereichsreinigung"},
        {"SelectClean", "Limpieza seleccionada", "Ausgewählte Reinigung"},
        {"Pause", "Pausado", "Pausiert"},
        {"BackCharging", "Volviendo a la base", "Rückkehr zur Ladestation"},
        {"PileCharging", "Cargando en la base", "Lädt an der Station"},
        {"DirCharging", "Cargando", "Lädt"},
        {"Hibernating", "Hibernando", "Ruhezustand"},
        {"Map/position unavailable.", "Mapa/posición no disponible.", "Karte/Position nicht verfügbar."},
        {"Map: cached position.", "Mapa: posición en caché.", "Karte: zwischengespeicherte Position."},
        {"Robot location unavailable.", "Ubicación del robot no disponible.", "Roboterposition nicht verfügbar."},
        {"Robot error cleared", "Error del robot resuelto", "Roboterfehler behoben"},
        {"Robot error", "Error del robot", "Roboterfehler"},
        {"Left wheel is suspended", "Rueda izquierda en el aire", "Linkes Rad in der Luft"},
        {"Place the robot on a level floor.", "Coloca el robot sobre un suelo nivelado.", "Stelle den Roboter auf einen ebenen Boden."},
        {"Main brush is tangled", "Cepillo principal atascado", "Hauptbürste blockiert"},
        {"Check the main brush for obstructions.", "Revisa si hay obstrucciones en el cepillo principal.", "Prüfe die Hauptbürste auf Blockaden."},
        {"Right wheel is suspended", "Rueda derecha en el aire", "Rechtes Rad in der Luft"},
        {"Left wheel is tangled", "Rueda izquierda atascada", "Linkes Rad blockiert"},
        {"Check the left wheel for obstructions.", "Revisa si hay obstrucciones en la rueda izquierda.", "Prüfe das linke Rad auf Blockaden."},
        {"Right wheel is tangled", "Rueda derecha atascada", "Rechtes Rad blockiert"},
        {"Check the right wheel for obstructions.", "Revisa si hay obstrucciones en la rueda derecha.", "Prüfe das rechte Rad auf Blockaden."},
        {"Side brush is tangled", "Cepillo lateral atascado", "Seitenbürste blockiert"},
        {"Check the side brush for obstructions.", "Revisa si hay obstrucciones en el cepillo lateral.", "Prüfe die Seitenbürste auf Blockaden."},
        {"Collision sensor fault", "Fallo del sensor de colisión", "Fehler am Stoßsensor"},
        {"Check that the bumper moves freely.", "Comprueba que el parachoques se mueve libremente.", "Prüfe, ob sich der Stoßfänger frei bewegen lässt."},
        {"Dustbin is missing", "Falta el depósito de polvo", "Staubbehälter fehlt"},
        {"Check that the dustbin is installed correctly.", "Comprueba que el depósito de polvo está bien colocado.", "Prüfe, ob der Staubbehälter richtig eingesetzt ist."},
        {"Water tank is missing", "Falta el depósito de agua", "Wassertank fehlt"},
        {"Check that the water tank is installed correctly.", "Comprueba que el depósito de agua está bien colocado.", "Prüfe, ob der Wassertank richtig eingesetzt ist."},
        {"Cliff sensor fault", "Fallo del sensor anticaídas", "Fehler am Absturzsensor"},
        {"Clean the cliff sensors and place the robot on a level floor.", "Limpia los sensores anticaídas y coloca el robot sobre un suelo nivelado.", "Reinige die Absturzsensoren und stelle den Roboter auf einen ebenen Boden."},
        {"Vacuum motor obstruction", "Obstrucción del motor de aspiración", "Saugmotor blockiert"},
        {"Check the suction inlet and airflow path.", "Revisa la entrada de aspiración y el conducto de aire.", "Prüfe die Saugöffnung und den Luftkanal."},
        {"Operating current is too high", "Corriente de funcionamiento demasiado alta", "Betriebsstrom zu hoch"},
        {"Check for blocked wheels, brushes or airflow.", "Revisa si hay ruedas, cepillos o conductos de aire bloqueados.", "Prüfe Räder, Bürsten und Luftkanal auf Blockaden."},
        {"Bottom not opened while charging", "Parte inferior no abierta durante la carga", "Unterseite beim Laden nicht geöffnet"},
        {"The vendor description is ambiguous; inspect the robot and charging setup.", "La descripción del fabricante es ambigua; revisa el robot y la base de carga.", "Die Herstellerbeschreibung ist unklar; prüfe Roboter und Ladestation."},
        {"Robot is stuck", "Robot atascado", "Roboter steckt fest"},
        {"Free the robot and clear nearby obstacles.", "Libera el robot y retira los obstáculos cercanos.", "Befreie den Roboter und entferne Hindernisse in der Nähe."},
        {"Robot is trapped", "Robot atrapado", "Roboter eingeschlossen"},
        {"Move the robot to an accessible area.", "Mueve el robot a una zona despejada.", "Stelle den Roboter an einen frei zugänglichen Ort."},
        {"Laser cover is stuck", "Cubierta del láser atascada", "Laserabdeckung blockiert"},
        {"Check that the laser cover is unobstructed.", "Comprueba que la cubierta del láser no esté obstruida.", "Prüfe, ob die Laserabdeckung frei ist."},
        {"Laser sensor fault", "Fallo del sensor láser", "Fehler am Lasersensor"},
        {"Check the laser sensor for obstructions.", "Revisa si hay obstrucciones en el sensor láser.", "Prüfe den Lasersensor auf Blockaden."},
        {"Wall sensor is blocked", "Sensor de pared bloqueado", "Wandsensor blockiert"},
        {"Clean the wall sensor.", "Limpia el sensor de pared.", "Reinige den Wandsensor."},
        {"Virtual wall or forbidden zone configuration error", "Error de configuración de pared virtual o zona prohibida", "Fehler bei virtueller Wand oder Sperrzone"},
        {"Review the map restrictions and the robot position.", "Revisa las restricciones del mapa y la posición del robot.", "Prüfe die Kartensperren und die Position des Roboters."},
        {"Charging fault", "Fallo de carga", "Ladefehler"},
        {"Check the dock, charging contacts and power supply.", "Revisa la base, los contactos de carga y la alimentación.", "Prüfe Ladestation, Ladekontakte und Stromversorgung."},
        {"Robot lifted: wheels are off the floor", "Robot levantado: las ruedas no tocan el suelo", "Roboter angehoben: Räder haben keinen Bodenkontakt"},
        {"Unknown robot error (code %d)\nVendor status: %.64s", "Error desconocido del robot (código %d)\nEstado del fabricante: %.64s", "Unbekannter Roboterfehler (Code %d)\nHerstellerstatus: %.64s"},
        {"Unmapped robot error: %.64s", "Error del robot sin identificar: %.64s", "Nicht zugeordneter Roboterfehler: %.64s"},
        {"Command failed. Check robot status in the web.", "La orden falló. Consulta el estado del robot en la web.", "Der Befehl ist fehlgeschlagen. Prüfe den Roboterstatus in der Weboberfläche."},
        {"Low battery · %d%%", "Batería baja · %d%%", "Niedriger Akkustand · %d%%"},
        {"Robot restarted\nInternet connection available · Telegram reachable", "Robot reiniciado\nConexión a Internet disponible · Telegram accesible", "Roboter neu gestartet\nInternetverbindung verfügbar · Telegram erreichbar"},
        {"Internet connection restored · Telegram reachable", "Conexión a Internet restablecida · Telegram accesible", "Internetverbindung wiederhergestellt · Telegram erreichbar"},
        {"Statistics unavailable", "Estadísticas no disponibles", "Statistik nicht verfügbar"},
        {"%s\n%.1f %s · %.0f min · Battery %d%%", "%s\n%.1f %s · %.0f min · Batería %d%%", "%s\n%.1f %s · %.0f Min. · Akku %d%%"},
        {"%s\n%.1f %s · %.0f min", "%s\n%.1f %s · %.0f min", "%s\n%.1f %s · %.0f Min."},
        {"Cleaning finished", "Limpieza terminada", "Reinigung beendet"},
        {"Recorded map and route", "Mapa y recorrido registrados", "Gespeicherte Karte und Route"},
        {"Report date", "Fecha del informe", "Berichtsdatum"},
        {"Report date: %s\n%.950s", "Fecha del informe: %s\n%.950s", "Berichtsdatum: %s\n%.950s"},
        {"Low battery", "Batería baja", "Niedriger Akkustand"},
        {"Battery", "Batería", "Akku"},
        {"Status", "Estado", "Status"},
        {"Status: %.64s\nError: %.64s\nBattery: %s\nWi-Fi: %s\nUptime: %s\nCPU load: %s\nRAM: %s\nDisk: %s", "Estado: %.64s\nError: %.64s\nBatería: %s\nWi-Fi: %s\nTiempo encendido: %s\nCarga de CPU: %s\nRAM: %s\nDisco: %s", "Status: %.64s\nFehler: %.64s\nAkku: %s\nWi-Fi: %s\nBetriebszeit: %s\nCPU-Auslastung: %s\nRAM: %s\nSpeicher: %s"},
        {"Error", "Error", "Fehler"},
        {"Uptime", "Tiempo encendido", "Betriebszeit"},
        {"CPU load", "Carga de CPU", "CPU-Auslastung"},
        {"Disk", "Disco", "Speicher"},
        {"Partial cleaning report · Returning to dock / charging; completion not confirmed", "Informe parcial de limpieza · Volviendo a la base o cargando; finalización sin confirmar", "Teilweiser Reinigungsbericht · Rückkehr zur Station oder Laden; Abschluss nicht bestätigt"},
    };
    int language = tg_language();
    for (size_t i = 0; i < sizeof phrases / sizeof *phrases; i++)
        if (!strcmp(english, phrases[i].en))
            return language == 1 ? phrases[i].es : phrases[i].de;
    return english;
}

static void tg_error_text(char *out, size_t cap, int code, const char *name) {
    if (!tg_language()) {
        zigma_error_text(out, cap, code, name);
        return;
    }
    const struct zigma_error *e = zigma_error_lookup(code, name);
    if (e)
        snprintf(out, cap, "%s (%s %d)\n%s", tg_phrase(e->description),
                 tg_language() == 1 ? "código" : "Code", e->code, tg_phrase(e->advice));
    else if (code > 0)
        snprintf(out, cap, tg_phrase("Unknown robot error (code %d)\nVendor status: %.64s"),
                 code, name ? name : "unknown");
    else
        snprintf(out, cap, tg_phrase("Unmapped robot error: %.64s"), name ? name : "unknown");
}
