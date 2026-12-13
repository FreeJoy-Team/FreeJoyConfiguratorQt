MIN_QT_VERSION = 6.6.0
macx: MIN_QT_VERSION = 6.9.0

!versionAtLeast(QT_VERSION, $$MIN_QT_VERSION) {
    error("FreeJoy Configurator requires Qt $$MIN_QT_VERSION or newer on this platform. Found Qt $$QT_VERSION")
}
