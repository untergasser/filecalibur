#-------------------------------------------------
#
# Project created by QtCreator 2012-10-30T12:21:53
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = Filecalibur
TEMPLATE = app

mac {
    ICON = files/Logo_mac.icns
}

win32 {
    RC_FILE = filecalibur.rc
}

RESOURCES += resource.qrc

SOURCES += main.cpp\
    mainwindow.cpp \
    collection.cpp \
    hashtypes.cpp \
    duplicatedirs.cpp \
    duplicatesbynumber.cpp \
    filemanager.cpp \
    filemanagermodels.cpp \
    pathconflicts.cpp \
    pathorder.cpp \
    syncpreview.cpp \
    filecopier.cpp \
    dialoghelper.cpp \
    dialogcalchash.cpp \
    dialoghashtypes.cpp \
    dialogerrormessage.cpp \
    filedatamodel.cpp \
    dialogrunhashdeep.cpp \
    dialogrsync.cpp \
    dialogrunrsync.cpp \
    dialogmodifypath.cpp \
    dialogremovepath.cpp \
    dialogextractpath.cpp \
    dialogremovefiles.cpp \
    dialogaddfiles.cpp \
    dialogjoinfiles.cpp \
    dialogoptions.cpp \
    dialogpositivehashing.cpp \
    dialognegativehashing.cpp \
    dialogcompletehashing.cpp \
    dialogfindduplicates.cpp \
    dialogduplicatedirs.cpp \
    dialogreferencedirs.cpp \
    dialogpathconflicts.cpp \
    dialogdifftool.cpp \
    dialogcopyfiles.cpp \
    dialogdeletefiles.cpp \
    dialogdelemptydir.cpp \
    dialogabout.cpp \
    dialogmanual.cpp \
    dialogfindlongname.cpp \
    dialogfindfiles.cpp \
    dialogduplicatesbynumber.cpp \
    dialogfilemanagerstart.cpp \
    dialogfilemanager.cpp

HEADERS  += mainwindow.h \
    collection.h \
    hashtypes.h \
    duplicatedirs.h \
    duplicatesbynumber.h \
    filemanager.h \
    filemanagermodels.h \
    pathconflicts.h \
    pathorder.h \
    syncpreview.h \
    filecopier.h \
    dialoghelper.h \
    dialogcalchash.h \
    dialoghashtypes.h \
    dialogerrormessage.h \
    filedatamodel.h \
    dialogrunhashdeep.h \
    dialogrsync.h \
    dialogrunrsync.h \
    dialogmodifypath.h \
    dialogremovepath.h \
    dialogextractpath.h \
    dialogremovefiles.h \
    dialogaddfiles.h \
    dialogjoinfiles.h \
    dialogoptions.h \
    dialogpositivehashing.h \
    dialognegativehashing.h \
    dialogcompletehashing.h \
    dialogfindduplicates.h \
    dialogduplicatedirs.h \
    dialogreferencedirs.h \
    dialogpathconflicts.h \
    dialogdifftool.h \
    dialogcopyfiles.h \
    dialogdeletefiles.h \
    dialogdelemptydir.h \
    dialogabout.h \
    dialogmanual.h \
    dialogfindlongname.h \
    dialogfindfiles.h \
    dialogduplicatesbynumber.h \
    dialogfilemanagerstart.h \
    dialogfilemanager.h

FORMS    += mainwindow.ui \
    dialogcalchash.ui \
    dialoghashtypes.ui \
    dialogerrormessage.ui \
    dialogrunhashdeep.ui \
    dialogrsync.ui \
    dialogrunrsync.ui \
    dialogmodifypath.ui \
    dialogremovepath.ui \
    dialogextractpath.ui \
    dialogremovefiles.ui \
    dialogaddfiles.ui \
    dialogjoinfiles.ui \
    dialogoptions.ui \
    dialogpositivehashing.ui \
    dialognegativehashing.ui \
    dialogcompletehashing.ui \
    dialogfindduplicates.ui \
    dialogduplicatedirs.ui \
    dialogreferencedirs.ui \
    dialogpathconflicts.ui \
    dialogdifftool.ui \
    dialogcopyfiles.ui \
    dialogdeletefiles.ui \
    dialogdelemptydir.ui \
    dialogabout.ui \
    dialogmanual.ui \
    dialogfindlongname.ui \
    dialogfindfiles.ui \
    dialogduplicatesbynumber.ui \
    dialogfilemanagerstart.ui \
    dialogfilemanager.ui

TRANSLATIONS    += spreadsheet_de.ts

RESOURCES += \
    translations.qrc
