// FreeLSS web interface
// Plain ES module, no build step. The 3D viewer loads /vendor/three-bundle.min.js on demand.

// ---------------------------------------------------------------------------
// Translations
// ---------------------------------------------------------------------------

const I18N = {
	en: {
		'nav.scan': 'Scan', 'nav.camera': 'Camera', 'nav.presets': 'Presets', 'nav.hardware': 'Hardware', 'nav.system': 'System',
		'common.cancel': 'Cancel', 'common.confirm': 'Confirm', 'common.save': 'Save', 'common.refresh': 'Refresh',
		'common.delete': 'Delete', 'common.download': 'Download', 'common.back': 'Back', 'common.on': 'On', 'common.off': 'Off',
		'common.loading': 'Loading…', 'common.error': 'Error', 'common.none': 'None',
		'status.idle': 'Ready', 'status.offline': 'Offline', 'status.scanning': 'Scanning {p}%', 'status.photos': 'Photos {p}%', 'status.debug': 'Debug', 'status.working': 'Working…',
		'banner.disk': 'Low disk space: {mb} MB free. Delete old scans to make room.',
		'banner.mock': 'No camera detected — a simulated camera is used. Check the ribbon cable and run "rpicam-hello --list-cameras".',

		'scan.title': 'Scan', 'scan.subtitle': 'Place the object in the center of the turntable, then start the scan.',
		'scan.range': 'Rotation', 'scan.start': 'Start scan', 'scan.preset': 'Preset',
		'scan.camera': 'Camera', 'scan.frames': 'Frames / turn', 'scan.lasers': 'Lasers', 'scan.outputs': 'Outputs',
		'scan.running': 'Scan in progress', 'scan.photosRunning': 'Capturing photos', 'scan.remaining': '{m} min remaining', 'scan.lessThanMinute': 'Less than a minute remaining',
		'scan.stop': 'Stop', 'scan.stopConfirm': 'Stop the current scan? The points captured so far will be lost.',
		'scan.live3d': 'Live 3D view', 'scan.preview': 'Live preview',
		'scan.history': 'Previous scans', 'scan.empty': 'No scans yet.',
		'scan.view3d': 'View 3D', 'scan.deleteConfirm': 'Delete the scan of {date}? This cannot be undone.', 'scan.deleted': 'Scan deleted.',
		'scan.started': 'Scan started.', 'scan.noPly': 'No PLY',

		'laser.left': 'Left', 'laser.right': 'Right', 'laser.both': 'Both',

		'camera.title': 'Camera & calibration', 'camera.subtitle': 'Live view, lasers, turntable and calibration tools.',
		'camera.lines': 'Calibration lines', 'camera.pause': 'Pause', 'camera.resume': 'Resume', 'camera.paused': 'Paused',
		'camera.lasers': 'Lasers', 'camera.leftLaser': 'Left laser', 'camera.rightLaser': 'Right laser', 'camera.allOff': 'All off',
		'camera.table': 'Turntable', 'camera.rotate': 'Rotate', 'camera.disableMotor': 'Release motor',
		'camera.exposure': 'Exposure', 'camera.light': 'Lighting',
		'camera.calibration': 'Calibration',
		'camera.autoCal': 'Auto-calibrate', 'camera.autoCalHint': 'Detects the camera distance and the laser positions. Place the calibration pattern (or a flat vertical card) in the center first.',
		'camera.laserCal': 'Correct laser alignment', 'camera.laserCalHint': 'Computes the laser planes. Requires a full resolution camera mode.',
		'camera.debug': 'Debug images', 'camera.debugHint': 'Captures the images used for laser detection with the current preset.',
		'camera.busy': 'Camera unavailable while scanning.',

		'presets.title': 'Scan presets', 'presets.subtitle': 'Camera and image processing settings used for scanning.',
		'presets.active': 'Active preset', 'presets.saveNew': 'Save as new…', 'presets.newName': 'Name of the new preset',
		'presets.deleteConfirm': 'Delete the preset "{name}"?', 'presets.saved': 'Preset saved.',
		'presets.sec.capture': 'Capture', 'presets.sec.detection': 'Laser detection', 'presets.sec.output': 'Output files',

		'hw.title': 'Hardware setup', 'hw.subtitle': 'Geometry of your scanner and wiring of the Raspberry Pi.',
		'hw.sec.general': 'General', 'hw.sec.geometry': 'Geometry', 'hw.sec.lasers': 'Lasers', 'hw.sec.motor': 'Turntable motor (A4988 / DRV8825)',
		'hw.sec.lighting': 'Lighting', 'hw.sec.camera': 'Camera', 'hw.sec.advanced': 'Advanced',
		'hw.restore': 'Restore defaults', 'hw.restoreConfirm': 'Restore the default hardware setup? Your calibration will be lost.',
		'hw.system': 'System', 'hw.physicalPin': 'physical pin {n}', 'hw.notOnHeader': 'not on the 40-pin header',
		'hw.calibrated': 'Laser planes calibrated', 'hw.yes': 'Yes', 'hw.no': 'No',

		'sys.title': 'System', 'sys.subtitle': 'Network, security, logs and power.',
		'sys.network': 'Network', 'sys.interfaces': 'Interfaces', 'sys.noIp': 'no address',
		'sys.wifi': 'Wi-Fi', 'sys.scanWifi': 'Search networks', 'sys.connected': 'Connected to {name}', 'sys.notConnected': 'Not connected to Wi-Fi',
		'sys.ssid': 'Network name (SSID)', 'sys.password': 'Password', 'sys.connect': 'Connect',
		'sys.wifiWarn': 'If the scanner changes network you will lose this page. Reconnect with http://{host}/',
		'sys.security': 'Password protection', 'sys.enableAuth': 'Require a password', 'sys.enableAuthHint': 'The browser will ask for it (any user name).',
		'sys.pw1': 'New password', 'sys.pw2': 'Repeat password',
		'sys.shares': 'Network shares (SMB)', 'sys.serverPath': 'Server path', 'sys.username': 'User name', 'sys.workgroup': 'Workgroup', 'sys.mount': 'Mount', 'sys.unmount': 'Unmount', 'sys.noShares': 'No network share mounted.',
		'sys.photos': 'Photo sequence', 'sys.photosHint': 'Takes one photo per frame for photogrammetry and writes them to a network share.', 'sys.photosLaser': 'Also save laser images', 'sys.photosStart': 'Capture photos', 'sys.destination': 'Destination',
		'sys.logs': 'Logs', 'sys.power': 'Power', 'sys.reboot': 'Reboot', 'sys.shutdown': 'Shut down',
		'sys.rebootConfirm': 'Reboot the scanner?', 'sys.shutdownConfirm': 'Shut down the scanner? You will need to unplug and replug it to start it again.',
		'sys.about': 'About', 'sys.licenses': 'Licenses',

		'viewer.points': '{n} points', 'viewer.pointSize': 'Point size', 'viewer.colors': 'Colors',
		'viewer.colors.scan': 'Scan colors', 'viewer.colors.height': 'Height', 'viewer.colors.solid': 'Solid',
		'viewer.autoRotate': 'Auto-rotate', 'viewer.reset': 'Reset view', 'viewer.reload': 'Reload', 'viewer.autoReload': 'Auto reload',
		'viewer.live': 'Live scan', 'viewer.noPoints': 'No points yet.', 'viewer.webglError': 'Your browser does not support WebGL.',
		'viewer.grid': 'Turntable grid',
	},
	fr: {
		'nav.scan': 'Scan', 'nav.camera': 'Caméra', 'nav.presets': 'Profils', 'nav.hardware': 'Matériel', 'nav.system': 'Système',
		'common.cancel': 'Annuler', 'common.confirm': 'Confirmer', 'common.save': 'Enregistrer', 'common.refresh': 'Actualiser',
		'common.delete': 'Supprimer', 'common.download': 'Télécharger', 'common.back': 'Retour', 'common.on': 'Allumé', 'common.off': 'Éteint',
		'common.loading': 'Chargement…', 'common.error': 'Erreur', 'common.none': 'Aucun',
		'status.idle': 'Prêt', 'status.offline': 'Hors ligne', 'status.scanning': 'Scan {p} %', 'status.photos': 'Photos {p} %', 'status.debug': 'Débogage', 'status.working': 'En cours…',
		'banner.disk': 'Espace disque faible : {mb} Mo libres. Supprimez d’anciens scans.',
		'banner.mock': 'Aucune caméra détectée — une caméra simulée est utilisée. Vérifiez la nappe et lancez « rpicam-hello --list-cameras ».',

		'scan.title': 'Scan', 'scan.subtitle': 'Placez l’objet au centre du plateau puis lancez le scan.',
		'scan.range': 'Rotation', 'scan.start': 'Lancer le scan', 'scan.preset': 'Profil',
		'scan.camera': 'Caméra', 'scan.frames': 'Images / tour', 'scan.lasers': 'Lasers', 'scan.outputs': 'Fichiers',
		'scan.running': 'Scan en cours', 'scan.photosRunning': 'Capture de photos', 'scan.remaining': 'Encore {m} min', 'scan.lessThanMinute': 'Moins d’une minute',
		'scan.stop': 'Arrêter', 'scan.stopConfirm': 'Arrêter le scan en cours ? Les points déjà capturés seront perdus.',
		'scan.live3d': 'Vue 3D en direct', 'scan.preview': 'Aperçu en direct',
		'scan.history': 'Scans précédents', 'scan.empty': 'Aucun scan pour l’instant.',
		'scan.view3d': 'Voir en 3D', 'scan.deleteConfirm': 'Supprimer le scan du {date} ? Action irréversible.', 'scan.deleted': 'Scan supprimé.',
		'scan.started': 'Scan démarré.', 'scan.noPly': 'Pas de PLY',

		'laser.left': 'Gauche', 'laser.right': 'Droit', 'laser.both': 'Les deux',

		'camera.title': 'Caméra et calibration', 'camera.subtitle': 'Vue en direct, lasers, plateau et outils de calibration.',
		'camera.lines': 'Lignes de calibration', 'camera.pause': 'Pause', 'camera.resume': 'Reprendre', 'camera.paused': 'En pause',
		'camera.lasers': 'Lasers', 'camera.leftLaser': 'Laser gauche', 'camera.rightLaser': 'Laser droit', 'camera.allOff': 'Tout éteindre',
		'camera.table': 'Plateau tournant', 'camera.rotate': 'Tourner', 'camera.disableMotor': 'Relâcher le moteur',
		'camera.exposure': 'Exposition', 'camera.light': 'Éclairage',
		'camera.calibration': 'Calibration',
		'camera.autoCal': 'Calibration auto', 'camera.autoCalHint': 'Détecte la distance de la caméra et la position des lasers. Placez d’abord la mire (ou une carte plate verticale) au centre.',
		'camera.laserCal': 'Corriger l’alignement des lasers', 'camera.laserCalHint': 'Calcule les plans laser. Nécessite un mode caméra pleine résolution.',
		'camera.debug': 'Images de débogage', 'camera.debugHint': 'Capture les images utilisées pour la détection du laser avec le profil actuel.',
		'camera.busy': 'Caméra indisponible pendant un scan.',

		'presets.title': 'Profils de scan', 'presets.subtitle': 'Réglages de la caméra et du traitement d’image utilisés pour scanner.',
		'presets.active': 'Profil actif', 'presets.saveNew': 'Enregistrer sous…', 'presets.newName': 'Nom du nouveau profil',
		'presets.deleteConfirm': 'Supprimer le profil « {name} » ?', 'presets.saved': 'Profil enregistré.',
		'presets.sec.capture': 'Capture', 'presets.sec.detection': 'Détection du laser', 'presets.sec.output': 'Fichiers générés',

		'hw.title': 'Configuration matérielle', 'hw.subtitle': 'Géométrie du scanner et câblage du Raspberry Pi.',
		'hw.sec.general': 'Général', 'hw.sec.geometry': 'Géométrie', 'hw.sec.lasers': 'Lasers', 'hw.sec.motor': 'Moteur du plateau (A4988 / DRV8825)',
		'hw.sec.lighting': 'Éclairage', 'hw.sec.camera': 'Caméra', 'hw.sec.advanced': 'Avancé',
		'hw.restore': 'Valeurs par défaut', 'hw.restoreConfirm': 'Restaurer la configuration matérielle par défaut ? La calibration sera perdue.',
		'hw.system': 'Système', 'hw.physicalPin': 'broche physique {n}', 'hw.notOnHeader': 'hors du connecteur 40 broches',
		'hw.calibrated': 'Plans laser calibrés', 'hw.yes': 'Oui', 'hw.no': 'Non',

		'sys.title': 'Système', 'sys.subtitle': 'Réseau, sécurité, journaux et alimentation.',
		'sys.network': 'Réseau', 'sys.interfaces': 'Interfaces', 'sys.noIp': 'pas d’adresse',
		'sys.wifi': 'Wi-Fi', 'sys.scanWifi': 'Rechercher', 'sys.connected': 'Connecté à {name}', 'sys.notConnected': 'Pas connecté en Wi-Fi',
		'sys.ssid': 'Nom du réseau (SSID)', 'sys.password': 'Mot de passe', 'sys.connect': 'Se connecter',
		'sys.wifiWarn': 'Si le scanner change de réseau, cette page sera perdue. Reconnectez-vous via http://{host}/',
		'sys.security': 'Protection par mot de passe', 'sys.enableAuth': 'Exiger un mot de passe', 'sys.enableAuthHint': 'Le navigateur le demandera (nom d’utilisateur libre).',
		'sys.pw1': 'Nouveau mot de passe', 'sys.pw2': 'Confirmer le mot de passe',
		'sys.shares': 'Partages réseau (SMB)', 'sys.serverPath': 'Chemin du serveur', 'sys.username': 'Utilisateur', 'sys.workgroup': 'Groupe de travail', 'sys.mount': 'Monter', 'sys.unmount': 'Démonter', 'sys.noShares': 'Aucun partage monté.',
		'sys.photos': 'Séquence de photos', 'sys.photosHint': 'Prend une photo par image pour la photogrammétrie et l’enregistre sur un partage réseau.', 'sys.photosLaser': 'Enregistrer aussi les images laser', 'sys.photosStart': 'Capturer', 'sys.destination': 'Destination',
		'sys.logs': 'Journal', 'sys.power': 'Alimentation', 'sys.reboot': 'Redémarrer', 'sys.shutdown': 'Éteindre',
		'sys.rebootConfirm': 'Redémarrer le scanner ?', 'sys.shutdownConfirm': 'Éteindre le scanner ? Il faudra le débrancher et le rebrancher pour le redémarrer.',
		'sys.about': 'À propos', 'sys.licenses': 'Licences',

		'viewer.points': '{n} points', 'viewer.pointSize': 'Taille des points', 'viewer.colors': 'Couleurs',
		'viewer.colors.scan': 'Couleurs du scan', 'viewer.colors.height': 'Hauteur', 'viewer.colors.solid': 'Unie',
		'viewer.autoRotate': 'Rotation auto', 'viewer.reset': 'Réinitialiser la vue', 'viewer.reload': 'Recharger', 'viewer.autoReload': 'Rechargement auto',
		'viewer.live': 'Scan en direct', 'viewer.noPoints': 'Pas encore de points.', 'viewer.webglError': 'Votre navigateur ne prend pas en charge WebGL.',
		'viewer.grid': 'Grille du plateau',
	},
};

// Form field definitions: [name, en label, fr label, en hint, fr hint]
const FIELD_TEXT = {
	PROFILE_NAME: ['Name', 'Nom', 'Saving with a different name creates a new preset.', 'Enregistrer avec un autre nom crée un nouveau profil.'],
	LASER_SELECTION: ['Lasers used', 'Lasers utilisés'],
	CAMERA_MODE: ['Camera mode', 'Mode caméra', 'Still modes give the best image quality, video modes are faster.', 'Les modes photo donnent la meilleure qualité, les modes vidéo sont plus rapides.'],
	CAMERA_EXPOSURE_TIME: ['Exposure time', 'Temps d’exposition', 'A fixed short exposure makes the laser line sharper.', 'Une exposition courte et fixe rend la ligne laser plus nette.'],
	FRAMES_PER_REVOLUTION: ['Frames per revolution', 'Images par tour', 'More frames = more detail but a longer scan. Default 800.', 'Plus d’images = plus de détails mais un scan plus long. 800 par défaut.'],
	STABILITY_DELAY: ['Stability delay', 'Délai de stabilisation', 'Pause after each turntable move.', 'Pause après chaque mouvement du plateau.'],
	NOISE_REMOVAL_SETTING: ['Noise removal', 'Suppression du bruit'],
	IMAGE_THRESHOLD_MODE: ['Detection mode', 'Mode de détection', 'Adaptive (low/medium/high) needs no threshold. Static uses the threshold below.', 'Adaptatif (faible/moyen/élevé) : pas de seuil. Statique : utilise le seuil ci-dessous.'],
	LASER_MAGNITUDE_THRESHOLD: ['Laser threshold', 'Seuil laser', 'Static mode only: brightness difference between laser on and off.', 'Mode statique : différence de luminosité laser allumé / éteint.'],
	MIN_LASER_WIDTH: ['Min laser width', 'Largeur laser min.'],
	MAX_LASER_WIDTH: ['Max laser width', 'Largeur laser max.'],
	GROUND_PLANE_HEIGHT: ['Ground plane height', 'Hauteur du sol', 'Points below this height are discarded.', 'Les points sous cette hauteur sont ignorés.'],
	GENERATE_PLY: ['PLY point cloud', 'Nuage de points PLY', 'Required for the 3D viewer.', 'Nécessaire pour la visionneuse 3D.'],
	PLY_DATA_FORMAT: ['PLY format', 'Format PLY'],
	GENERATE_STL: ['STL mesh', 'Maillage STL'],
	GENERATE_XYZ: ['XYZ point cloud', 'Nuage de points XYZ'],
	SEPARATE_LASERS_BY_COLOR: ['Separate lasers by color', 'Séparer les lasers par couleur', 'Calibration aid: left and right laser points get different colors.', 'Aide à la calibration : points des lasers gauche et droit en couleurs différentes.'],
	CREATE_BASE_FOR_OBJECT: ['Add a flat base', 'Ajouter un socle plat', 'Makes the STL easier to 3D print.', 'Facilite l’impression 3D du STL.'],

	UNIT_OF_LENGTH: ['Unit of length', 'Unité de longueur', 'Values are converted when you save.', 'Les valeurs sont converties à l’enregistrement.'],
	SERIAL_NUMBER: ['Serial number', 'Numéro de série'],
	CAMERA_X: ['Camera X', 'Caméra X'],
	CAMERA_Y: ['Camera height (Y)', 'Hauteur caméra (Y)', 'From the turntable surface to the lens center.', 'De la surface du plateau au centre de l’objectif.'],
	CAMERA_Z: ['Camera distance (Z)', 'Distance caméra (Z)', 'From the turntable center to the lens.', 'Du centre du plateau à l’objectif.'],
	RIGHT_LASER_X: ['Right laser X', 'Laser droit X', 'Horizontal distance from the camera.', 'Distance horizontale à la caméra.'],
	LEFT_LASER_X: ['Left laser X', 'Laser gauche X', 'Horizontal distance from the camera (negative).', 'Distance horizontale à la caméra (négative).'],
	RIGHT_LASER_Y: ['Right laser Y', 'Laser droit Y'], RIGHT_LASER_Z: ['Right laser Z', 'Laser droit Z'],
	LEFT_LASER_Y: ['Left laser Y', 'Laser gauche Y'], LEFT_LASER_Z: ['Left laser Z', 'Laser gauche Z'],
	MAX_OBJECT_SIZE: ['Max object size', 'Taille max. de l’objet', 'Points farther than this from the center are ignored.', 'Les points plus loin du centre sont ignorés.'],
	RIGHT_LASER_PIN: ['Right laser GPIO', 'GPIO laser droit'],
	LEFT_LASER_PIN: ['Left laser GPIO', 'GPIO laser gauche'],
	LASER_ON_VALUE: ['Laser on level', 'Niveau laser allumé'],
	STEPS_PER_REVOLUTION: ['Steps per revolution', 'Pas par tour', 'Motor steps × microstepping × gear ratio. Default 3200.', 'Pas moteur × micro-pas × rapport de réduction. 3200 par défaut.'],
	ENABLE_PIN: ['Enable GPIO', 'GPIO Enable'],
	STEP_PIN: ['Step GPIO', 'GPIO Step'],
	DIRECTION_PIN: ['Direction GPIO', 'GPIO Direction'],
	DIRECTION_VALUE: ['Direction level', 'Niveau direction', 'Change it if the table turns the wrong way.', 'À changer si le plateau tourne dans le mauvais sens.'],
	STEP_DELAY: ['Step delay', 'Délai entre pas', 'Controls the rotation speed.', 'Règle la vitesse de rotation.'],
	RESPONSE_DELAY: ['Driver response delay', 'Délai de réponse du driver'],
	ENABLE_LIGHTING: ['Lighting control', 'Commande de l’éclairage', 'PWM-dimmed light on a GPIO. Restart FreeLSS after changing.', 'Lumière gradable en PWM sur un GPIO. Redémarrer FreeLSS après modification.'],
	LIGHTING_PIN: ['Lighting GPIO', 'GPIO éclairage'],
	OVERRIDE_FOCAL_LENGTH: ['Override focal length', 'Forcer la focale', 'Needed for the HQ / Global Shutter cameras and third-party lenses.', 'Nécessaire pour les caméras HQ / Global Shutter et les objectifs tiers.'],
	OVERRIDDEN_FOCAL_LENGTH: ['Focal length', 'Focale'],
	CAMERA_ORIENTATION: ['Image orientation', 'Orientation de l’image', 'Use “Rotated 180°” if the camera is mounted upside down.', 'Choisir « Rotation 180° » si la caméra est montée à l’envers.'],
	FLIP_RED_BLUE: ['Swap red and blue', 'Inverser rouge et bleu', 'Only if the colors of the camera image look wrong.', 'Seulement si les couleurs de l’image sont fausses.'],
	ENABLE_POINT_CLOUD_RENDERER: ['Live preview while scanning', 'Aperçu pendant le scan', 'Server-side rendering of the points during the scan.', 'Rendu des points par le Raspberry Pi pendant le scan.'],
	ENABLE_EXPERIMENTAL: ['Experimental features', 'Fonctions expérimentales', 'Network shares and photo sequences.', 'Partages réseau et séquences de photos.'],
};

const OPTION_TEXT = {
	exposure: [['Auto', 'Auto'], ['Very short (2.5 ms)', 'Très courte (2,5 ms)'], ['Short (5 ms)', 'Courte (5 ms)'], ['Medium (15 ms)', 'Moyenne (15 ms)'], ['Long (50 ms)', 'Longue (50 ms)'], ['Very long (150 ms)', 'Très longue (150 ms)']],
	laser: [['Left', 'Gauche'], ['Right', 'Droit'], ['Both', 'Les deux']],
	level4: [['Disabled', 'Désactivé'], ['Low', 'Faible'], ['Medium', 'Moyen'], ['High', 'Élevé']],
	threshold: [['Static', 'Statique'], ['Adaptive – low', 'Adaptatif – faible'], ['Adaptive – medium', 'Adaptatif – moyen'], ['Adaptive – high', 'Adaptatif – élevé']],
	ply: [['ASCII', 'ASCII'], ['Binary', 'Binaire']],
	units: { 1: ['Millimeters', 'Millimètres'], 3: ['Centimeters', 'Centimètres'], 2: ['Inches', 'Pouces'] },
	level: [['LOW (0)', 'BAS (0)'], ['HIGH (1)', 'HAUT (1)']],
	orientation: [['Normal', 'Normale'], ['Rotated 180°', 'Rotation 180°'], ['Horizontal mirror', 'Miroir horizontal'], ['Vertical mirror', 'Miroir vertical']],
};

// BCM GPIO number -> physical pin on the 40 pin header
const PHYSICAL_PIN = { 2: 3, 3: 5, 4: 7, 17: 11, 27: 13, 22: 15, 10: 19, 9: 21, 11: 23, 0: 27, 5: 29, 6: 31, 13: 33, 19: 35, 26: 37,
	14: 8, 15: 10, 18: 12, 23: 16, 24: 18, 25: 22, 8: 24, 7: 26, 1: 28, 12: 32, 16: 36, 20: 38, 21: 40 };

let lang = localStorage.getItem('freelss.lang') || ((navigator.language || 'en').toLowerCase().startsWith('fr') ? 'fr' : 'en');

function t(key, vars) {
	let str = (I18N[lang] && I18N[lang][key]) || I18N.en[key] || key;
	if (vars) {
		for (const [k, v] of Object.entries(vars)) str = str.replaceAll('{' + k + '}', v);
	}
	return str;
}

const L = lang === 'fr' ? 1 : 0;
const fieldLabel = (name) => (FIELD_TEXT[name] || [name, name])[L];
const fieldHint = (name) => (FIELD_TEXT[name] || [])[2 + L] || '';
const optionList = (key) => OPTION_TEXT[key].map((o, i) => [i, o[L]]);

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

const $ = (sel, root = document) => root.querySelector(sel);
const $$ = (sel, root = document) => [...root.querySelectorAll(sel)];

function esc(value) {
	return String(value ?? '').replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
}

// Preset names are stored HTML-encoded by the server
function decodeEntities(str) {
	const area = document.createElement('textarea');
	area.innerHTML = str;
	return area.value;
}

function formatBytes(bytes) {
	if (bytes < 1024) return bytes + ' B';
	const units = ['KB', 'MB', 'GB'];
	let value = bytes;
	let unit = -1;
	do { value /= 1024; unit++; } while (value >= 1024 && unit < units.length - 1);
	return value.toFixed(value < 10 ? 1 : 0) + ' ' + units[unit];
}

function formatDate(epochSec) {
	return new Date(epochSec * 1000).toLocaleString(lang === 'fr' ? 'fr-FR' : undefined, { dateStyle: 'medium', timeStyle: 'short' });
}

function formatNumber(value) {
	if (typeof value !== 'number') return value;
	return Math.round(value * 1000) / 1000;
}

function toast(message, isError = false) {
	if (!message) return;
	const el = document.createElement('div');
	el.className = 'toast' + (isError ? ' error' : '');
	el.textContent = message;
	$('#toasts').appendChild(el);
	setTimeout(() => el.remove(), isError ? 7000 : 4000);
}

function confirmDialog(text, okLabel) {
	const dialog = $('#confirmDialog');
	$('#confirmText').textContent = text;
	$('#confirmOk').textContent = okLabel || t('common.confirm');
	dialog.returnValue = '';
	dialog.showModal();
	return new Promise((resolve) => {
		dialog.addEventListener('close', () => resolve(dialog.returnValue === 'ok'), { once: true });
	});
}

class ApiError extends Error {}

async function apiGet(path) {
	const res = await fetch(path, { cache: 'no-store' });
	let data;
	try { data = await res.json(); } catch { throw new ApiError(`${res.status} ${res.statusText}`); }
	if (!res.ok || data.ok === false) throw new ApiError(data.message || `${res.status} ${res.statusText}`);
	return data;
}

async function apiPost(path, params = {}) {
	const body = params instanceof URLSearchParams ? params : new URLSearchParams(params);
	const res = await fetch(path, { method: 'POST', body });
	let data;
	try { data = await res.json(); } catch { throw new ApiError(`${res.status} ${res.statusText}`); }
	if (!res.ok || data.ok === false) throw new ApiError(data.message || `${res.status} ${res.statusText}`);
	return data;
}

/** Runs an async action with a busy button and toast feedback */
async function withButton(button, action, { successToast = true } = {}) {
	if (button) { button.classList.add('busy'); button.disabled = true; }
	try {
		const result = await action();
		if (successToast && result && result.message) toast(result.message);
		return result;
	} catch (err) {
		toast(err.message || String(err), true);
		return null;
	} finally {
		if (button) { button.classList.remove('busy'); button.disabled = false; }
	}
}

/** Starts a background operation on the scanner and waits for its result */
async function runJob(path, params = {}) {
	const started = await apiPost(path, params);
	const id = started.job;
	for (;;) {
		await new Promise((resolve) => setTimeout(resolve, 1000));
		let st;
		try { st = await apiGet('/api/status'); } catch { continue; }
		const job = st.job;
		if (job && job.id === id && !job.running) {
			if (!job.ok) throw new ApiError(job.message || t('common.error'));
			return job;
		}
	}
}

// ---------------------------------------------------------------------------
// Form builder
// ---------------------------------------------------------------------------

function fieldHtml(def, values, units) {
	const name = def.name;
	const value = values[name];
	const label = esc(def.label || fieldLabel(name));
	const hint = def.hint !== undefined ? def.hint : fieldHint(name);
	const hintHtml = hint ? `<p class="hint">${esc(hint)}</p>` : '';
	const id = 'f_' + name;
	const unit = def.unit === 'length' ? units : def.unit;

	if (def.type === 'switch') {
		return `<label class="switch"><input type="checkbox" name="${name}" ${value ? 'checked' : ''}>
			<span><span class="label">${label}</span>${hint ? `<span class="hint">${esc(hint)}</span>` : ''}</span></label>`;
	}

	if (def.type === 'select') {
		const options = def.options.map(([v, text]) =>
			`<option value="${esc(v)}" ${String(v) === String(value) ? 'selected' : ''}>${esc(text)}</option>`).join('');
		return `<div class="field"><label for="${id}">${label}</label><select id="${id}" name="${name}">${options}</select>${hintHtml}</div>`;
	}

	let display = def.decode ? decodeEntities(value ?? '') : formatNumber(value);
	const attrs = [
		`id="${id}"`, `name="${name}"`, `value="${esc(display)}"`,
		`type="${def.type === 'number' ? 'number' : (def.type || 'text')}"`,
		def.type === 'number' ? `step="${def.step || 'any'}"` : '',
		def.min !== undefined ? `min="${def.min}"` : '',
		def.max !== undefined ? `max="${def.max}"` : '',
		def.readonly ? 'readonly' : '',
		def.required ? 'required' : '',
		def.pin ? 'data-pin' : '',
	].join(' ');

	const input = unit ? `<div class="input-unit"><input ${attrs}><span>${esc(unit)}</span></div>` : `<input ${attrs}>`;
	const pinHint = def.pin ? `<p class="hint" data-pin-hint="${name}"></p>` : '';
	return `<div class="field"><label for="${id}">${label}</label>${input}${hintHtml}${pinHint}</div>`;
}

function formHtml(sections, values, units) {
	return sections.map((section) => {
		const fields = section.fields.filter((f) => !f.hidden);
		const normal = fields.filter((f) => f.type !== 'switch').map((f) => fieldHtml(f, values, units)).join('');
		const switches = fields.filter((f) => f.type === 'switch').map((f) => fieldHtml(f, values, units)).join('');
		return `<section class="form-section"><h3>${esc(section.title)}</h3>
			${normal ? `<div class="form-grid">${normal}</div>` : ''}
			${switches ? `<div class="stack" style="margin-top:${normal ? 16 : 0}px">${switches}</div>` : ''}
		</section>`;
	}).join('');
}

function updatePinHints(form) {
	for (const input of $$('input[data-pin]', form)) {
		const hint = $(`[data-pin-hint="${input.name}"]`, form);
		const n = parseInt(input.value, 10);
		hint.textContent = PHYSICAL_PIN[n] !== undefined ? 'GPIO' + n + ' → ' + t('hw.physicalPin', { n: PHYSICAL_PIN[n] }) : t('hw.notOnHeader');
	}
}

// ---------------------------------------------------------------------------
// Status polling
// ---------------------------------------------------------------------------

let status = null;
let statusListeners = [];
let statusTimer = null;

async function pollStatus() {
	clearTimeout(statusTimer);
	const pill = $('#statusPill');
	try {
		const previous = status;
		status = await apiGet('/api/status');
		const scan = status.scan;
		pill.classList.remove('offline');
		pill.classList.toggle('busy', scan.running);
		if (scan.running) {
			const p = Math.floor(scan.percent || 0);
			pill.textContent = scan.task === 'photos' ? t('status.photos', { p }) : scan.task === 'debug' ? t('status.debug') : t('status.scanning', { p });
		} else if (status.job && status.job.running) {
			pill.classList.add('busy');
			pill.textContent = t('status.working');
		} else {
			pill.textContent = t('status.idle');
		}

		const disk = $('#diskBanner');
		disk.hidden = !status.lowDiskSpace;
		disk.textContent = t('banner.disk', { mb: status.freeSpaceMb });
		if (status.hardware.mockCamera !== undefined) $('#mockBanner').hidden = !status.hardware.mockCamera;
		$('#mockBanner').textContent = t('banner.mock');

		for (const listener of statusListeners) listener(status, previous);
	} catch (err) {
		pill.classList.remove('busy');
		pill.classList.add('offline');
		pill.textContent = t('status.offline');
	}
	statusTimer = setTimeout(pollStatus, status && status.scan.running ? 1500 : 4000);
}

function onStatus(listener) {
	statusListeners.push(listener);
	if (status) listener(status, null);
}

// ---------------------------------------------------------------------------
// Router
// ---------------------------------------------------------------------------

let cleanupFns = [];

function addCleanup(fn) { cleanupFns.push(fn); }

function runCleanup() {
	for (const fn of cleanupFns) { try { fn(); } catch (e) { console.error(e); } }
	cleanupFns = [];
	statusListeners = [];
}

const routes = {
	scan: renderScanPage,
	camera: renderCameraPage,
	presets: renderPresetsPage,
	hardware: renderHardwarePage,
	system: renderSystemPage,
	view: renderViewerPage,
};

async function route() {
	runCleanup();
	const parts = (location.hash.replace(/^#\/?/, '') || 'scan').split('/');
	const name = routes[parts[0]] ? parts[0] : 'scan';
	for (const link of $$('#tabs a')) link.classList.toggle('active', link.dataset.route === name);
	const view = $('#view');
	view.innerHTML = `<p class="empty">${t('common.loading')}</p>`;
	try {
		await routes[name](view, parts.slice(1));
	} catch (err) {
		view.innerHTML = `<div class="card"><h2>${t('common.error')}</h2><p>${esc(err.message)}</p></div>`;
	}
	view.focus({ preventScroll: true });
}

function applyStaticTranslations() {
	document.documentElement.lang = lang;
	for (const el of $$('[data-i18n]')) el.textContent = t(el.dataset.i18n);
	$('#langBtn').textContent = lang.toUpperCase();
}

// ---------------------------------------------------------------------------
// Scan page
// ---------------------------------------------------------------------------

async function renderScanPage(view) {
	view.innerHTML = `
		<div class="page-head"><div><h1>${t('scan.title')}</h1><p>${t('scan.subtitle')}</p></div></div>
		<div id="scanTop"></div>
		<div class="card" style="margin-top:20px">
			<div class="row" style="margin-bottom:14px"><h2>${t('scan.history')}</h2><span class="spacer"></span>
				<button class="btn small ghost" id="refreshScans">${t('common.refresh')}</button></div>
			<div id="scanList" class="scan-list"><p class="empty">${t('common.loading')}</p></div>
		</div>`;

	$('#refreshScans').addEventListener('click', loadScans);

	let mode = null;
	let previewTimer = null;
	addCleanup(() => clearTimeout(previewTimer));

	onStatus(async (st, prev) => {
		const running = st.scan.running;
		if (mode !== (running ? 'running' : 'idle')) {
			mode = running ? 'running' : 'idle';
			clearTimeout(previewTimer);
			if (running) renderRunning(st); else await renderIdle();
			if (prev && prev.scan.running && !running) loadScans();
		}
		if (running) updateRunning(st);
	});

	loadScans();

	function renderRunning(st) {
		const isScan = st.scan.task === 'scan';
		$('#scanTop').innerHTML = `
			<div class="grid ${isScan && st.pointCloudRenderer ? 'sidebar' : ''}">
				<div class="card stack">
					<h2>${isScan ? t('scan.running') : t('scan.photosRunning')}</h2>
					<div class="row"><span class="big-number" id="pct">0%</span><span class="spacer"></span><span class="hint" id="remaining"></span></div>
					<div class="progress"><div id="bar" style="width:0%"></div></div>
					<p class="hint" id="progressLabel"></p>
					<div class="row">
						<button class="btn danger" id="stopScan">${t('scan.stop')}</button>
						${isScan ? `<a class="btn" href="#/view/live">${t('scan.live3d')}</a>` : ''}
					</div>
				</div>
				${isScan && st.pointCloudRenderer ? `<div class="card"><h2>${t('scan.preview')}</h2><img class="preview-img" id="previewImg" alt=""></div>` : ''}
			</div>`;

		$('#stopScan').addEventListener('click', async (e) => {
			if (await confirmDialog(t('scan.stopConfirm'), t('scan.stop'))) {
				await withButton(e.target, () => apiPost('/api/scan/stop'));
				pollStatus();
			}
		});

		const img = $('#previewImg');
		if (img) {
			let angle = 0;
			const refresh = () => {
				angle = (angle + 30) % 360;
				const next = new Image();
				next.onload = next.onerror = () => {
					if (next.naturalWidth) img.src = next.src;
					previewTimer = setTimeout(refresh, 3000);
				};
				next.src = `/renderImage?ROTATION=${angle}&PIXEL_RADIUS=1&WIDTH=640&t=${Date.now()}`;
			};
			refresh();
		}
	}

	function updateRunning(st) {
		const pct = Math.max(0, Math.min(100, st.scan.percent || 0));
		const pctEl = $('#pct');
		if (!pctEl) return;
		pctEl.textContent = Math.floor(pct) + '%';
		$('#bar').style.width = pct + '%';
		$('#progressLabel').textContent = st.scan.label || '';
		const minutes = (st.scan.remainingSec || 0) / 60;
		$('#remaining').textContent = minutes >= 1 ? t('scan.remaining', { m: Math.round(minutes) }) : (pct > 1 ? t('scan.lessThanMinute') : '');
	}

	async function renderIdle() {
		const top = $('#scanTop');
		let presets;
		try { presets = await apiGet('/api/presets'); } catch (err) { top.innerHTML = `<div class="card"><p>${esc(err.message)}</p></div>`; return; }
		const v = presets.values;
		const modes = Object.fromEntries(presets.options.cameraModes.map((m) => [m.value, m.label]));
		const outputs = [v.GENERATE_PLY && 'PLY', v.GENERATE_STL && 'STL', v.GENERATE_XYZ && 'XYZ'].filter(Boolean).join(' · ') || t('common.none');
		const presetOptions = presets.presets.map((p) =>
			`<option value="${p.id}" ${p.id === presets.activeId ? 'selected' : ''}>${esc(decodeEntities(p.name))}</option>`).join('');

		top.innerHTML = `
			<div class="card hero">
				<div class="stack">
					<div class="grid two" style="gap:14px">
						<div class="field"><label for="presetSel">${t('scan.preset')}</label><select id="presetSel">${presetOptions}</select></div>
						<div class="field"><label for="degrees">${t('scan.range')}</label>
							<div class="input-unit"><input id="degrees" type="number" min="1" max="360" step="1" value="360"><span>°</span></div></div>
					</div>
					<dl class="kv">
						<dt>${t('scan.camera')}</dt><dd>${esc(modes[v.CAMERA_MODE] || '—')}</dd>
						<dt>${t('scan.frames')}</dt><dd>${esc(v.FRAMES_PER_REVOLUTION)}</dd>
						<dt>${t('scan.lasers')}</dt><dd>${esc(optionList('laser')[v.LASER_SELECTION]?.[1] || '')}</dd>
						<dt>${t('scan.outputs')}</dt><dd>${esc(outputs)}</dd>
					</dl>
				</div>
				<button class="btn primary big" id="startScan">
					<svg class="icon" viewBox="0 0 24 24"><path d="M7 4l12 8-12 8z"/></svg>${t('scan.start')}</button>
			</div>`;

		$('#presetSel').addEventListener('change', async (e) => {
			const result = await withButton(null, () => apiPost('/api/presets/activate', { id: e.target.value }));
			if (result) { mode = null; renderIdle().then(() => { mode = 'idle'; }); }
		});

		$('#startScan').addEventListener('click', async (e) => {
			const degrees = $('#degrees').value || '360';
			const result = await withButton(e.currentTarget, () => apiPost('/api/scan/start', { degrees }), { successToast: false });
			if (result) { toast(t('scan.started')); pollStatus(); }
		});
	}

	async function loadScans() {
		const list = $('#scanList');
		if (!list) return;
		try {
			const data = await apiGet('/api/scans');
			if (!data.scans.length) { list.innerHTML = `<p class="empty">${t('scan.empty')}</p>`; return; }
			list.innerHTML = data.scans.map((scan) => {
				const chips = scan.files.map((f) =>
					`<a class="chip" href="${esc(f.url)}" download>${esc(f.ext.toUpperCase())} <small>${formatBytes(f.size)}</small></a>`).join('');
				const thumb = scan.hasPly
					? `<img class="scan-thumb" loading="lazy" alt="" src="/renderImage?id=${scan.id}&WIDTH=320&PIXEL_RADIUS=1">`
					: `<div class="scan-thumb placeholder">${t('scan.noPly')}</div>`;
				return `<div class="scan-item" data-id="${scan.id}">
					${scan.hasPly ? `<a href="#/view/${scan.id}">${thumb}</a>` : thumb}
					<div><div class="scan-title">${esc(formatDate(scan.id))}</div><div class="chips">${chips}</div></div>
					<div class="row end">
						${scan.hasPly ? `<a class="btn small" href="#/view/${scan.id}">${t('scan.view3d')}</a>` : ''}
						<button class="btn small danger" data-delete="${scan.id}">${t('common.delete')}</button>
					</div>
				</div>`;
			}).join('');

			for (const button of $$('[data-delete]', list)) {
				button.addEventListener('click', async () => {
					const id = button.dataset.delete;
					if (!(await confirmDialog(t('scan.deleteConfirm', { date: formatDate(id) }), t('common.delete')))) return;
					const result = await withButton(button, () => apiPost('/api/scans/delete', { id }), { successToast: false });
					if (result) { toast(t('scan.deleted')); loadScans(); }
				});
			}
		} catch (err) {
			list.innerHTML = `<p class="empty">${esc(err.message)}</p>`;
		}
	}
}

// ---------------------------------------------------------------------------
// Camera page
// ---------------------------------------------------------------------------

async function renderCameraPage(view) {
	const presets = await apiGet('/api/presets');

	view.innerHTML = `
		<div class="page-head"><div><h1>${t('camera.title')}</h1><p>${t('camera.subtitle')}</p></div></div>
		<div class="grid sidebar">
			<div class="stack">
				<div class="card">
					<div class="row" style="margin-bottom:12px">
						<label class="switch" style="padding:0"><input type="checkbox" id="showLines"><span class="label">${t('camera.lines')}</span></label>
						<span class="spacer"></span>
						<button class="btn small" id="pauseBtn">${t('camera.pause')}</button>
					</div>
					<div class="camera-frame"><img id="camImg" alt=""><span class="overlay" id="camInfo"></span></div>
				</div>
				<div class="card" id="debugCard" hidden><h2>${t('camera.debug')}</h2><div class="gallery" id="gallery"></div></div>
			</div>
			<div class="stack">
				<div class="card stack">
					<h2>${t('camera.lasers')}</h2>
					<div class="btn-grid">
						<button class="btn" id="laserLeft">${t('camera.leftLaser')}</button>
						<button class="btn" id="laserRight">${t('camera.rightLaser')}</button>
					</div>
					<button class="btn ghost small" id="lasersOff">${t('camera.allOff')}</button>
				</div>
				<div class="card stack">
					<h2>${t('camera.table')}</h2>
					<div class="row" style="flex-wrap:nowrap">
						<div class="input-unit" style="flex:1"><input id="rotateDeg" type="number" value="90" min="1" max="3600"><span>°</span></div>
						<button class="btn" id="rotateBtn">${t('camera.rotate')}</button>
					</div>
					<button class="btn ghost small" id="motorOff">${t('camera.disableMotor')}</button>
				</div>
				<div class="card stack">
					<h2>${t('camera.exposure')}</h2>
					<select id="exposureSel">${optionList('exposure').map(([v, l]) =>
						`<option value="${v}" ${v === presets.values.CAMERA_EXPOSURE_TIME ? 'selected' : ''}>${esc(l)}</option>`).join('')}</select>
					<div id="lightBox" hidden>
						<div class="row"><strong>${t('camera.light')}</strong><span class="spacer"></span><span id="lightVal" class="mono"></span></div>
						<input type="range" id="lightRange" min="0" max="100" step="1">
					</div>
				</div>
				<div class="card stack">
					<h2>${t('camera.calibration')}</h2>
					<button class="btn primary" id="autoCal">${t('camera.autoCal')}</button>
					<p class="hint">${t('camera.autoCalHint')}</p>
					<button class="btn" id="laserCal">${t('camera.laserCal')}</button>
					<p class="hint">${t('camera.laserCalHint')}</p>
					<button class="btn" id="debugBtn">${t('camera.debug')}</button>
					<p class="hint">${t('camera.debugHint')}</p>
				</div>
			</div>
		</div>`;

	// Live camera loop
	const img = $('#camImg');
	let paused = false;
	let stopped = false;
	let currentUrl = null;
	let timer = null;
	let busyActions = 0;

	async function nextFrame() {
		if (stopped) return;
		if (paused || busyActions > 0 || document.hidden || (status && (status.scan.running || status.job?.running))) {
			$('#camInfo').textContent = status && status.scan.running ? t('camera.busy') : (paused ? t('camera.paused') : '');
			timer = setTimeout(nextFrame, 500);
			return;
		}
		const lines = $('#showLines').checked;
		try {
			const started = performance.now();
			const res = await fetch((lines ? '/camImageL' : '/camImage') + '?t=' + Date.now(), { cache: 'no-store' });
			if (res.ok && res.headers.get('content-type')?.startsWith('image/')) {
				const blob = await res.blob();
				const url = URL.createObjectURL(blob);
				img.src = url;
				if (currentUrl) URL.revokeObjectURL(currentUrl);
				currentUrl = url;
				const ms = Math.round(performance.now() - started);
				$('#camInfo').textContent = status?.hardware?.cameraResolution ? `${status.hardware.camera} · ${status.hardware.imageWidth}×${status.hardware.imageHeight} · ${ms} ms` : '';
			}
		} catch { /* retry */ }
		timer = setTimeout(nextFrame, 150);
	}

	addCleanup(() => { stopped = true; clearTimeout(timer); if (currentUrl) URL.revokeObjectURL(currentUrl); });
	nextFrame();

	$('#pauseBtn').addEventListener('click', (e) => {
		paused = !paused;
		e.target.textContent = paused ? t('camera.resume') : t('camera.pause');
	});

	// Wraps hardware actions so that the camera loop does not compete with them
	const hw = async (button, action) => {
		busyActions++;
		try { return await withButton(button, action); } finally { busyActions--; pollStatus(); }
	};

	const updateLasers = (st) => {
		$('#laserLeft').classList.toggle('on', !!st.hardware.leftLaser);
		$('#laserRight').classList.toggle('on', !!st.hardware.rightLaser);
		const lightBox = $('#lightBox');
		lightBox.hidden = !st.hardware.lightingEnabled;
		if (document.activeElement !== $('#lightRange')) {
			$('#lightRange').value = st.hardware.lightIntensity;
			$('#lightVal').textContent = st.hardware.lightIntensity + '%';
		}
	};
	onStatus(updateLasers);

	$('#laserLeft').addEventListener('click', (e) => hw(e.target, () => apiPost('/api/laser', { side: 'left' })));
	$('#laserRight').addEventListener('click', (e) => hw(e.target, () => apiPost('/api/laser', { side: 'right' })));
	$('#lasersOff').addEventListener('click', (e) => hw(e.target, () => apiPost('/api/lasers/off')));
	$('#rotateBtn').addEventListener('click', (e) => hw(e.target, () => apiPost('/api/table/rotate', { degrees: $('#rotateDeg').value })));
	$('#motorOff').addEventListener('click', (e) => hw(e.target, () => apiPost('/api/table/disable')));
	$('#exposureSel').addEventListener('change', (e) => hw(null, () => apiPost('/api/exposure', { CAMERA_EXPOSURE_TIME: e.target.value })));
	$('#lightRange').addEventListener('input', (e) => { $('#lightVal').textContent = e.target.value + '%'; });
	$('#lightRange').addEventListener('change', (e) => hw(null, () => apiPost('/api/light', { intensity: e.target.value })));
	$('#autoCal').addEventListener('click', (e) => hw(e.target, () => runJob('/api/calibrate/auto')));
	$('#laserCal').addEventListener('click', (e) => hw(e.target, () => runJob('/api/calibrate/lasers')));
	$('#debugBtn').addEventListener('click', async (e) => {
		const result = await hw(e.target, () => runJob('/api/debug'));
		if (result && result.images) {
			$('#debugCard').hidden = false;
			$('#gallery').innerHTML = result.images.map((src) =>
				`<a href="${src}" target="_blank"><img src="${src}?t=${Date.now()}" alt=""></a>`).join('');
		}
	});
}

// ---------------------------------------------------------------------------
// Presets page
// ---------------------------------------------------------------------------

async function renderPresetsPage(view) {
	const data = await apiGet('/api/presets');
	const v = data.values;
	const cameraModes = data.options.cameraModes.map((m) => [m.value, m.label]);

	const sections = [
		{ title: t('presets.sec.capture'), fields: [
			{ name: 'PROFILE_NAME', decode: true, required: true },
			{ name: 'LASER_SELECTION', type: 'select', options: optionList('laser') },
			{ name: 'CAMERA_MODE', type: 'select', options: cameraModes },
			{ name: 'CAMERA_EXPOSURE_TIME', type: 'select', options: optionList('exposure') },
			{ name: 'FRAMES_PER_REVOLUTION', type: 'number', step: 1, min: 1 },
			{ name: 'STABILITY_DELAY', type: 'number', step: 1, min: 0, unit: 'µs' },
		] },
		{ title: t('presets.sec.detection'), fields: [
			{ name: 'IMAGE_THRESHOLD_MODE', type: 'select', options: optionList('threshold') },
			{ name: 'LASER_MAGNITUDE_THRESHOLD', type: 'number' },
			{ name: 'NOISE_REMOVAL_SETTING', type: 'select', options: optionList('level4') },
			{ name: 'MIN_LASER_WIDTH', type: 'number', step: 1, min: 1, unit: 'px' },
			{ name: 'MAX_LASER_WIDTH', type: 'number', step: 1, min: 1, unit: 'px' },
			{ name: 'GROUND_PLANE_HEIGHT', type: 'number', unit: 'length' },
		] },
		{ title: t('presets.sec.output'), fields: [
			{ name: 'PLY_DATA_FORMAT', type: 'select', options: optionList('ply') },
			{ name: 'GENERATE_PLY', type: 'switch' },
			{ name: 'GENERATE_STL', type: 'switch' },
			{ name: 'GENERATE_XYZ', type: 'switch' },
			{ name: 'CREATE_BASE_FOR_OBJECT', type: 'switch' },
			{ name: 'SEPARATE_LASERS_BY_COLOR', type: 'switch' },
		] },
	];

	const presetOptions = data.presets.map((p) =>
		`<option value="${p.id}" ${p.id === data.activeId ? 'selected' : ''}>${esc(decodeEntities(p.name))}</option>`).join('');

	view.innerHTML = `
		<div class="page-head">
			<div><h1>${t('presets.title')}</h1><p>${t('presets.subtitle')}</p></div>
			<div class="field" style="min-width:240px"><label for="presetSel">${t('presets.active')}</label><select id="presetSel">${presetOptions}</select></div>
		</div>
		<form class="card" id="presetForm" novalidate>
			${formHtml(sections, v, data.units)}
			<div class="form-actions">
				<button type="button" class="btn danger" id="deletePreset" ${data.presets.length <= 1 ? 'disabled' : ''}>${t('common.delete')}</button>
				<span class="spacer"></span>
				<button type="button" class="btn" id="saveAs">${t('presets.saveNew')}</button>
				<button type="submit" class="btn primary">${t('common.save')}</button>
			</div>
		</form>`;

	const form = $('#presetForm');
	const reload = () => renderPresetsPage(view);

	$('#presetSel').addEventListener('change', async (e) => {
		if (await withButton(null, () => apiPost('/api/presets/activate', { id: e.target.value }))) reload();
	});

	form.addEventListener('submit', async (e) => {
		e.preventDefault();
		const params = new URLSearchParams(new FormData(form));
		if (await withButton($('button[type=submit]', form), () => apiPost('/api/presets/save', params))) reload();
	});

	$('#saveAs').addEventListener('click', async (e) => {
		const name = prompt(t('presets.newName'), decodeEntities(v.PROFILE_NAME) + ' 2');
		if (!name) return;
		const params = new URLSearchParams(new FormData(form));
		params.set('PROFILE_NAME', name);
		if (await withButton(e.target, () => apiPost('/api/presets/save', params))) reload();
	});

	$('#deletePreset').addEventListener('click', async (e) => {
		if (!(await confirmDialog(t('presets.deleteConfirm', { name: decodeEntities(v.PROFILE_NAME) }), t('common.delete')))) return;
		if (await withButton(e.target, () => apiPost('/api/presets/delete'))) reload();
	});
}

// ---------------------------------------------------------------------------
// Hardware page
// ---------------------------------------------------------------------------

async function renderHardwarePage(view) {
	const data = await apiGet('/api/setup');
	const v = data.values;
	const sys = data.system;
	const units = Object.entries(OPTION_TEXT.units).map(([value, labels]) => [value, labels[L]]);

	const sections = [
		{ title: t('hw.sec.general'), fields: [
			{ name: 'UNIT_OF_LENGTH', type: 'select', options: units },
			{ name: 'SERIAL_NUMBER' },
		] },
		{ title: t('hw.sec.geometry'), fields: [
			{ name: 'CAMERA_Y', type: 'number', unit: 'length' },
			{ name: 'CAMERA_Z', type: 'number', unit: 'length' },
			{ name: 'RIGHT_LASER_X', type: 'number', unit: 'length' },
			{ name: 'LEFT_LASER_X', type: 'number', unit: 'length' },
			{ name: 'MAX_OBJECT_SIZE', type: 'number', unit: 'length' },
		] },
		{ title: t('hw.sec.lasers'), fields: [
			{ name: 'RIGHT_LASER_PIN', type: 'number', step: 1, min: 0, max: 27, pin: true },
			{ name: 'LEFT_LASER_PIN', type: 'number', step: 1, min: 0, max: 27, pin: true },
			{ name: 'LASER_ON_VALUE', type: 'select', options: optionList('level') },
		] },
		{ title: t('hw.sec.motor'), fields: [
			{ name: 'ENABLE_PIN', type: 'number', step: 1, min: 0, max: 27, pin: true },
			{ name: 'STEP_PIN', type: 'number', step: 1, min: 0, max: 27, pin: true },
			{ name: 'DIRECTION_PIN', type: 'number', step: 1, min: 0, max: 27, pin: true },
			{ name: 'DIRECTION_VALUE', type: 'select', options: optionList('level') },
			{ name: 'STEPS_PER_REVOLUTION', type: 'number', step: 1, min: 1 },
			{ name: 'STEP_DELAY', type: 'number', step: 1, min: 0, unit: 'µs' },
			{ name: 'RESPONSE_DELAY', type: 'number', step: 1, min: 0, unit: 'µs' },
		] },
		{ title: t('hw.sec.lighting'), fields: [
			{ name: 'LIGHTING_PIN', type: 'number', step: 1, min: 0, max: 27, pin: true },
			{ name: 'ENABLE_LIGHTING', type: 'switch' },
		] },
		{ title: t('hw.sec.camera'), fields: [
			{ name: 'CAMERA_ORIENTATION', type: 'select', options: optionList('orientation') },
			{ name: 'OVERRIDDEN_FOCAL_LENGTH', type: 'number', unit: 'mm' },
			{ name: 'OVERRIDE_FOCAL_LENGTH', type: 'switch' },
			{ name: 'FLIP_RED_BLUE', type: 'switch' },
		] },
		{ title: t('hw.sec.advanced'), fields: [
			{ name: 'ENABLE_POINT_CLOUD_RENDERER', type: 'switch' },
			{ name: 'ENABLE_EXPERIMENTAL', type: 'switch' },
		] },
	];

	const n = (x, digits = 2) => (typeof x === 'number' ? x.toFixed(digits) : x);

	view.innerHTML = `
		<div class="page-head"><div><h1>${t('hw.title')}</h1><p>${t('hw.subtitle')}</p></div></div>
		<div class="grid sidebar">
			<form class="card" id="setupForm" novalidate>
				${formHtml(sections, v, data.units)}
				<div class="form-actions">
					<button type="button" class="btn danger" id="restoreBtn">${t('hw.restore')}</button>
					<span class="spacer"></span>
					<button type="submit" class="btn primary">${t('common.save')}</button>
				</div>
			</form>
			<div class="card">
				<h2>${t('hw.system')}</h2>
				<dl class="kv">
					<dt>FreeLSS</dt><dd>${esc(sys.version)}</dd>
					<dt>Board</dt><dd>${esc(sys.board || '—')}</dd>
					<dt>OS</dt><dd>${esc(sys.os || '—')}</dd>
					<dt>Kernel</dt><dd>${esc(sys.kernel)}</dd>
					<dt>GPIO</dt><dd>${esc(sys.gpio)}</dd>
					<dt>${t('scan.camera')}</dt><dd>${esc(sys.camera)}</dd>
					<dt>Sensor</dt><dd>${n(sys.sensorWidthMm)} × ${n(sys.sensorHeightMm)} mm</dd>
					<dt>${fieldLabel('OVERRIDDEN_FOCAL_LENGTH')}</dt><dd>${n(sys.focalLengthMm)} mm</dd>
					<dt>${t('hw.calibrated')}</dt><dd>${sys.haveLaserPlaneNormals ? t('hw.yes') : t('hw.no')}</dd>
					<dt>Disk</dt><dd>${esc(sys.freeSpaceMb)} MB</dd>
				</dl>
			</div>
		</div>`;

	const form = $('#setupForm');
	updatePinHints(form);
	form.addEventListener('input', () => updatePinHints(form));

	form.addEventListener('submit', async (e) => {
		e.preventDefault();
		const params = new URLSearchParams(new FormData(form));
		if (await withButton($('button[type=submit]', form), () => apiPost('/api/setup/save', params))) renderHardwarePage(view);
	});

	$('#restoreBtn').addEventListener('click', async (e) => {
		if (!(await confirmDialog(t('hw.restoreConfirm'), t('hw.restore')))) return;
		if (await withButton(e.target, () => apiPost('/api/setup/restore'))) renderHardwarePage(view);
	});
}

// ---------------------------------------------------------------------------
// System page
// ---------------------------------------------------------------------------

async function renderSystemPage(view) {
	const [network, setup] = await Promise.all([apiGet('/api/network'), apiGet('/api/setup')]);
	const experimental = setup.values.ENABLE_EXPERIMENTAL;

	view.innerHTML = `
		<div class="page-head"><div><h1>${t('sys.title')}</h1><p>${t('sys.subtitle')}</p></div></div>
		<div class="grid two">
			<div class="card stack" id="networkCard"></div>
			<div class="stack">
				<form class="card stack" id="authForm">
					<h2>${t('sys.security')}</h2>
					<label class="switch"><input type="checkbox" name="ENABLE_AUTHENTICATION" ${setup.system.authEnabled ? 'checked' : ''}>
						<span><span class="label">${t('sys.enableAuth')}</span><span class="hint">${t('sys.enableAuthHint')}</span></span></label>
					<div class="form-grid">
						<div class="field"><label>${t('sys.pw1')}</label><input type="password" name="AUTH_PASSWORD1" autocomplete="new-password"></div>
						<div class="field"><label>${t('sys.pw2')}</label><input type="password" name="AUTH_PASSWORD2" autocomplete="new-password"></div>
					</div>
					<div class="row end"><button class="btn primary" type="submit">${t('common.save')}</button></div>
				</form>
				<div class="card stack">
					<h2>${t('sys.power')}</h2>
					<div class="btn-grid">
						<button class="btn" id="rebootBtn">${t('sys.reboot')}</button>
						<button class="btn danger" id="shutdownBtn">${t('sys.shutdown')}</button>
					</div>
				</div>
			</div>
			${experimental ? `<div class="card stack" id="sharesCard"></div><div class="card stack" id="photosCard"></div>` : ''}
			<div class="card stack" style="grid-column:1/-1">
				<div class="row"><h2>${t('sys.logs')}</h2><span class="spacer"></span><button class="btn small ghost" id="logsRefresh">${t('common.refresh')}</button></div>
				<div class="logs" id="logs"></div>
			</div>
			<div class="card" style="grid-column:1/-1">
				<h2>${t('sys.about')}</h2>
				<p class="hint">${esc(setup.system.version)} — GPL v3. <a href="https://github.com/hairu/freelss" target="_blank" rel="noopener">github.com/hairu/freelss</a> · <a href="/licenses.txt" target="_blank">${t('sys.licenses')}</a></p>
			</div>
		</div>`;

	renderNetwork(network);

	function renderNetwork(net) {
		const card = $('#networkCard');
		const rows = net.interfaces.map((i) =>
			`<tr><td class="mono">${esc(i.name)}</td><td class="mono">${esc(i.ip || t('sys.noIp'))}</td></tr>`).join('');
		const bars = (s) => [25, 50, 75, 100].map((th) => `<i class="${s >= th - 15 ? 'on' : ''}" style="height:${th / 7 + 2}px"></i>`).join('');
		const nets = net.networks.map((n) => `<option value="${esc(n.essid)}" ${n.active ? 'selected' : ''}>${esc(n.essid)} (${n.signal}%)${n.encrypted ? ' 🔒' : ''}</option>`).join('');

		card.innerHTML = `
			<h2>${t('sys.network')}</h2>
			<table><thead><tr><th>${t('sys.interfaces')}</th><th>IP</th></tr></thead><tbody>${rows}</tbody></table>
			<div class="row" style="margin-top:8px"><h3>${t('sys.wifi')}</h3><span class="spacer"></span>
				<button class="btn small" id="wifiScan">${t('sys.scanWifi')}</button></div>
			<p class="hint">${net.current ? t('sys.connected', { name: esc(net.current) }) : t('sys.notConnected')}</p>
			${net.networks.length ? `<table><tbody>${net.networks.map((n) =>
				`<tr><td>${esc(n.essid)}${n.active ? ' ✓' : ''}</td><td><span class="signal">${bars(n.signal)}</span></td><td class="hint">${n.encrypted ? '🔒' : ''}</td></tr>`).join('')}</tbody></table>` : ''}
			<form class="stack" id="wifiForm">
				<div class="form-grid">
					<div class="field"><label>${t('sys.ssid')}</label>
						${net.networks.length ? `<select name="WIFI_ESSID">${nets}</select>` : `<input name="WIFI_ESSID" required>`}</div>
					<div class="field"><label>${t('sys.password')}</label><input type="password" name="WIFI_PASSWORD" autocomplete="off"></div>
				</div>
				<p class="hint">${t('sys.wifiWarn', { host: esc(location.host) })}</p>
				<div class="row end"><button class="btn primary" type="submit">${t('sys.connect')}</button></div>
			</form>`;

		$('#wifiScan').addEventListener('click', async (e) => {
			const result = await withButton(e.target, () => apiPost('/api/network/scan'), { successToast: false });
			if (result) renderNetwork(result);
		});

		$('#wifiForm').addEventListener('submit', async (e) => {
			e.preventDefault();
			await withButton($('button[type=submit]', e.target), () => apiPost('/api/network/connect', new URLSearchParams(new FormData(e.target))));
		});
	}

	$('#authForm').addEventListener('submit', async (e) => {
		e.preventDefault();
		await withButton($('button[type=submit]', e.target), () => apiPost('/api/security/save', new URLSearchParams(new FormData(e.target))));
	});

	$('#rebootBtn').addEventListener('click', async (e) => {
		if (await confirmDialog(t('sys.rebootConfirm'), t('sys.reboot'))) withButton(e.target, () => apiPost('/api/system/reboot'));
	});
	$('#shutdownBtn').addEventListener('click', async (e) => {
		if (await confirmDialog(t('sys.shutdownConfirm'), t('sys.shutdown'))) withButton(e.target, () => apiPost('/api/system/shutdown'));
	});

	async function loadLogs() {
		try {
			const data = await apiGet('/api/logs');
			const box = $('#logs');
			const atBottom = box.scrollTop + box.clientHeight >= box.scrollHeight - 20;
			box.innerHTML = data.lines.map((l) =>
				`<div class="${l.level === 'error' ? 'error' : ''}"><time>${new Date(l.time * 1000).toLocaleTimeString()}</time>${esc(l.message)}</div>`).join('');
			if (atBottom) box.scrollTop = box.scrollHeight;
		} catch { /* ignore */ }
	}
	$('#logsRefresh').addEventListener('click', loadLogs);
	loadLogs();
	const logTimer = setInterval(loadLogs, 5000);
	addCleanup(() => clearInterval(logTimer));

	if (experimental) loadShares();

	async function loadShares() {
		const data = await apiGet('/api/mounts');
		const mounts = data.mounts;
		$('#sharesCard').innerHTML = `
			<h2>${t('sys.shares')}</h2>
			${mounts.length ? `<table><tbody>${mounts.map((m, i) =>
				`<tr><td class="mono">${esc(m)}</td><td style="text-align:right"><button class="btn small" data-unmount="${i}">${t('sys.unmount')}</button></td></tr>`).join('')}</tbody></table>`
				: `<p class="hint">${t('sys.noShares')}</p>`}
			<form class="stack" id="mountForm">
				<div class="form-grid">
					<div class="field"><label>${t('sys.serverPath')}</label><input name="MOUNT_SERVERPATH" placeholder="//server/share" required></div>
					<div class="field"><label>${t('sys.workgroup')}</label><input name="MOUNT_WORKGROUP" value="WORKGROUP"></div>
					<div class="field"><label>${t('sys.username')}</label><input name="MOUNT_USERNAME"></div>
					<div class="field"><label>${t('sys.password')}</label><input type="password" name="MOUNT_PASSWORD"></div>
				</div>
				<div class="row end"><button class="btn primary" type="submit">${t('sys.mount')}</button></div>
			</form>`;

		$('#photosCard').innerHTML = `
			<h2>${t('sys.photos')}</h2>
			<p class="hint">${t('sys.photosHint')}</p>
			<form class="stack" id="photosForm">
				<div class="field"><label>${t('sys.destination')}</label>
					<select name="PHOTO_MOUNT" ${mounts.length ? '' : 'disabled'}>${mounts.map((m, i) => `<option value="${i}">${esc(m)}</option>`).join('')}</select></div>
				<label class="switch"><input type="checkbox" name="PHOTO_WRITE_LASER_IMAGES"><span class="label">${t('sys.photosLaser')}</span></label>
				<div class="row end"><button class="btn primary" type="submit" ${mounts.length ? '' : 'disabled'}>${t('sys.photosStart')}</button></div>
			</form>`;

		$('#mountForm').addEventListener('submit', async (e) => {
			e.preventDefault();
			if (await withButton($('button[type=submit]', e.target), () => apiPost('/api/mounts/mount', new URLSearchParams(new FormData(e.target))))) loadShares();
		});
		for (const button of $$('[data-unmount]')) {
			button.addEventListener('click', async () => {
				if (await withButton(button, () => apiPost('/api/mounts/unmount', { MOUNT_INDEX: button.dataset.unmount }))) loadShares();
			});
		}
		$('#photosForm').addEventListener('submit', async (e) => {
			e.preventDefault();
			if (await withButton($('button[type=submit]', e.target), () => apiPost('/api/photos', new URLSearchParams(new FormData(e.target))))) {
				location.hash = '#/scan';
			}
		});
	}
}

// ---------------------------------------------------------------------------
// 3D viewer
// ---------------------------------------------------------------------------

let threePromise = null;
const loadThree = () => (threePromise ||= import('/vendor/three-bundle.min.js'));

async function renderViewerPage(view, params) {
	const id = params[0] || 'live';
	const live = id === 'live';
	const plyUrl = live ? '/livePly' : `/dl/${encodeURIComponent(id)}.ply`;
	const title = live ? t('viewer.live') : formatDate(id);

	view.innerHTML = `
		<div class="viewer" id="viewer">
			<div class="viewer-loading" id="viewerLoading">${t('common.loading')}</div>
			<div class="viewer-panel" id="viewerPanel">
				<div class="viewer-head">
					<a class="btn small" href="#/scan">←</a>
					<strong>${esc(title)}</strong>
					<button class="btn small" id="collapseBtn" title="">⌄</button>
				</div>
				<div class="hint" id="pointCount"></div>
				<div class="field"><label>${t('viewer.pointSize')}</label><input type="range" id="sizeRange" min="0.2" max="6" step="0.1" value="1.2"></div>
				<div class="field"><label>${t('viewer.colors')}</label>
					<select id="colorSel">
						<option value="scan">${t('viewer.colors.scan')}</option>
						<option value="height">${t('viewer.colors.height')}</option>
						<option value="solid">${t('viewer.colors.solid')}</option>
					</select></div>
				<label class="switch"><input type="checkbox" id="rotateChk"><span class="label">${t('viewer.autoRotate')}</span></label>
				<label class="switch"><input type="checkbox" id="gridChk" checked><span class="label">${t('viewer.grid')}</span></label>
				${live ? `<label class="switch"><input type="checkbox" id="autoReloadChk" checked><span class="label">${t('viewer.autoReload')}</span></label>` : ''}
				<div class="row">
					<button class="btn small" id="resetBtn">${t('viewer.reset')}</button>
					${live ? `<button class="btn small" id="reloadBtn">${t('viewer.reload')}</button>`
						: `<a class="btn small" href="${plyUrl}" download>${t('common.download')} PLY</a>`}
				</div>
			</div>
		</div>`;

	const THREE = await loadThree();
	const container = $('#viewer');
	if (!container) return;

	let renderer;
	try {
		renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
	} catch {
		$('#viewerLoading').textContent = t('viewer.webglError');
		return;
	}

	renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
	container.prepend(renderer.domElement);

	const scene = new THREE.Scene();
	const camera = new THREE.PerspectiveCamera(40, 1, 1, 100000);
	const controls = new THREE.OrbitControls(camera, renderer.domElement);
	controls.enableDamping = true;
	controls.autoRotateSpeed = 1.5;

	const material = new THREE.PointsMaterial({ size: 1.2, vertexColors: true, sizeAttenuation: true });
	let points = null;
	let grid = null;
	let originalColors = null;
	let fitted = false;
	let disposed = false;

	function resize() {
		const w = container.clientWidth;
		const h = container.clientHeight;
		renderer.setSize(w, h, false);
		camera.aspect = w / Math.max(1, h);
		camera.updateProjectionMatrix();
	}

	const observer = new ResizeObserver(resize);
	observer.observe(container);
	resize();

	function animate() {
		if (disposed) return;
		controls.update();
		renderer.render(scene, camera);
		requestAnimationFrame(animate);
	}
	animate();

	function fitView() {
		if (!points) return;
		const box = new THREE.Box3().setFromObject(points);
		const size = box.getSize(new THREE.Vector3());
		const center = box.getCenter(new THREE.Vector3());
		const radius = Math.max(size.x, size.y, size.z, 10);
		camera.position.set(center.x + radius * 0.9, center.y + radius * 0.7, center.z + radius * 1.6);
		controls.target.copy(center);
		camera.near = radius / 100;
		camera.far = radius * 100;
		camera.updateProjectionMatrix();
		controls.update();
	}

	function applyColors() {
		if (!points) return;
		const geometry = points.geometry;
		const mode = $('#colorSel').value;
		const count = geometry.attributes.position.count;
		const colors = new Float32Array(count * 3);
		if (mode === 'scan' && originalColors) {
			colors.set(originalColors);
		} else if (mode === 'height' || (mode === 'scan' && !originalColors)) {
			const pos = geometry.attributes.position.array;
			let min = Infinity, max = -Infinity;
			for (let i = 1; i < pos.length; i += 3) { min = Math.min(min, pos[i]); max = Math.max(max, pos[i]); }
			const color = new THREE.Color();
			for (let i = 0; i < count; i++) {
				const f = (pos[i * 3 + 1] - min) / Math.max(1e-6, max - min);
				color.setHSL(0.66 - f * 0.66, 0.85, 0.55);
				colors[i * 3] = color.r; colors[i * 3 + 1] = color.g; colors[i * 3 + 2] = color.b;
			}
		} else {
			colors.fill(0.85);
		}
		geometry.setAttribute('color', new THREE.Float32BufferAttribute(colors, 3));
	}

	async function load() {
		try {
			const res = await fetch(plyUrl + (live ? '?t=' + Date.now() : ''), { cache: 'no-store' });
			if (!res.ok) throw new Error(`${res.status} ${res.statusText}`);
			const buffer = await res.arrayBuffer();
			const geometry = new THREE.PLYLoader().parse(buffer);
			if (disposed) return;

			const count = geometry.attributes.position ? geometry.attributes.position.count : 0;
			$('#pointCount').textContent = t('viewer.points', { n: count.toLocaleString() });
			$('#viewerLoading').textContent = count ? '' : t('viewer.noPoints');
			if (!count) return;

			// Normalize the scan colors (8 bit sRGB in the PLY file) to linear floats
			originalColors = null;
			const colorAttr = geometry.attributes.color;
			if (colorAttr) {
				const scale = colorAttr.normalized || colorAttr.array instanceof Float32Array ? 1 : 1 / 255;
				const c = new THREE.Color();
				originalColors = new Float32Array(colorAttr.count * 3);
				for (let i = 0; i < colorAttr.count; i++) {
					c.setRGB(colorAttr.getX(i) * scale, colorAttr.getY(i) * scale, colorAttr.getZ(i) * scale, THREE.SRGBColorSpace);
					originalColors[i * 3] = c.r; originalColors[i * 3 + 1] = c.g; originalColors[i * 3 + 2] = c.b;
				}
			}

			if (points) { scene.remove(points); points.geometry.dispose(); }
			points = new THREE.Points(geometry, material);
			scene.add(points);
			applyColors();

			if (!grid) {
				const box = new THREE.Box3().setFromObject(points);
				const size = box.getSize(new THREE.Vector3());
				const extent = Math.max(size.x, size.z, 50) * 1.4;
				grid = new THREE.GridHelper(extent, 20, 0x666666, 0x333333);
				grid.position.y = box.min.y;
				scene.add(grid);
			}

			if (!fitted) { fitView(); fitted = true; }
		} catch (err) {
			$('#viewerLoading').textContent = err.message;
		}
	}

	await load();

	$('#sizeRange').addEventListener('input', (e) => { material.size = parseFloat(e.target.value); });
	$('#colorSel').addEventListener('change', applyColors);
	$('#rotateChk').addEventListener('change', (e) => { controls.autoRotate = e.target.checked; });
	$('#gridChk').addEventListener('change', (e) => { if (grid) grid.visible = e.target.checked; });
	$('#resetBtn').addEventListener('click', fitView);
	$('#collapseBtn').addEventListener('click', () => $('#viewerPanel').classList.toggle('collapsed'));

	let reloadTimer = null;
	if (live) {
		$('#reloadBtn').addEventListener('click', load);
		const schedule = () => {
			reloadTimer = setTimeout(async () => {
				if ($('#autoReloadChk')?.checked && status?.scan.running) await load();
				schedule();
			}, 5000);
		};
		schedule();
	}

	addCleanup(() => {
		disposed = true;
		clearTimeout(reloadTimer);
		observer.disconnect();
		controls.dispose();
		if (points) points.geometry.dispose();
		material.dispose();
		renderer.dispose();
	});
}

// ---------------------------------------------------------------------------
// Startup
// ---------------------------------------------------------------------------

$('#langBtn').addEventListener('click', () => {
	localStorage.setItem('freelss.lang', lang === 'fr' ? 'en' : 'fr');
	location.reload();
});

applyStaticTranslations();
window.addEventListener('hashchange', route);
pollStatus();
route();
