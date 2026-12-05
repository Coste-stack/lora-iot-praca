// Ustawienia Node-RED, wczytywane z /data/settings.js (patrz docker-compose.yml).
module.exports = {
    uiPort: 1880,
    flowFile: 'flows.json',
    // bez szyfrowania: w flows_cred.json są tylko odwołania ${ZMIENNA}, same hasła zostają w pliku .env
    credentialSecret: false,
    // 'memory' (domyślny): dane chwilowe; 'file': zapisywany na dysk, przeżywa restart
    contextStorage: {
        default: { module: 'memory' },
        file: { module: 'localfilesystem' },
    },
};
