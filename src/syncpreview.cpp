/****************************************************************************
**
**  (c) Copyright 2014 by Dr. Andreas Untergasser
**      All rights reserved.
**
**  This file is part of Filecalibur.
**
**  Filecalibur is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 3 of the License, or
**  (at your option) any later version.
**
**  Filecalibur is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with Filecalibur.  If not, see <http://www.gnu.org/licenses/>.
**
****************************************************************************/

#include "syncpreview.h"
#include "duplicatedirs.h"

#include <QDateTime>
#include <QDir>
#include <QHash>
#include <QLocale>

static const int maxNames = 10;

// Links in source and target are the main difference between the two programs
#ifdef Q_OS_WIN
static const bool isRobocopy = true;
#else
static const bool isRobocopy = false;
#endif

static void addName(QStringList &names, QString name)
{
    if (names.size() < maxNames) {
        names << name;
    } else if (names.size() == maxNames) {
        names << "...";
    }
}

static bool isLink(const QFileInfo &info)
{
    return (info.isSymLink() == true) or (info.isJunction() == true);
}

// Without the shortcuts of Windows (.lnk). They are files, but Qt shows the size and date of their target.
static bool isRealLink(const QFileInfo &info)
{
    return (info.isSymbolicLink() == true) or (info.isJunction() == true);
}

static bool isRealDir(const QFileInfo &info)
{
    return (info.isDir() == true) and (isLink(info) == false);
}

// On Windows upper and lower case mean the same file
static QString comparableName(const QFileInfo &info)
{
#ifdef Q_OS_WIN
    return info.fileName().toLower();
#else
    return info.fileName();
#endif
}

static QFileInfoList entriesOf(QString folder)
{
    return QDir(folder).entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDir::Name);
}

static QString withSlash(QString folder)
{
    if (folder.endsWith("/") == false) {
        folder.append("/");
    }
    return folder;
}

SyncPreview::SyncPreview(QString sourceDir, QString targetDir, bool withDelete)
{
    source = withSlash(sourceDir);
    target = withSlash(targetDir);
    isDeleting = withDelete;
    overwritten = 0;
    newerInTarget = 0;
    links = 0;
    unreadable = 0;
    progress = nullptr;
    seen = 0;
    stopped = false;
}

bool SyncPreview::compare(QWidget *parent)
{
    // How many files there are is only known at the end
    QProgressDialog dialog(tr("Comparing the directories..."), tr("Stop"), 0, 0, parent);
    dialog.setWindowModality(Qt::ApplicationModal);
    dialog.setMinimumDuration(1000);
    dialog.setValue(0);
    progress = &dialog;
    sinceUpdate.start();
    compareDir("");
    progress = nullptr;
    return stopped == false;
}

// Called for every file and directory
bool SyncPreview::isStopped()
{
    seen++;
    if ((stopped == false) and (sinceUpdate.elapsed() > 100)) {
        progress->setValue(seen);
        sinceUpdate.restart();
        stopped = progress->wasCanceled();
    }
    return stopped;
}

// The path inside of source and target is empty or ends with a slash
void SyncPreview::compareDir(QString inside)
{
    if (QFileInfo(source + inside).isReadable() == false) {
        unreadable++;
        return;
    }
    QHash<QString, QFileInfo> onlyInTarget;
    const QFileInfoList targetEntries = entriesOf(target + inside);
    for (const QFileInfo &entry : targetEntries) {
        onlyInTarget.insert(comparableName(entry), entry);
    }

    const QFileInfoList sourceEntries = entriesOf(source + inside);
    for (const QFileInfo &entry : sourceEntries) {
        if (isStopped() == true) {
            return;
        }
        bool isPresent = onlyInTarget.contains(comparableName(entry));
        QFileInfo present = onlyInTarget.take(comparableName(entry));
        if ((isLink(entry) == true) or ((entry.isDir() == false) and (entry.isFile() == false))) {
            // Both programs leave out links. With rsync what has their name in the target stays. For
            // robocopy this is not documented, so it is shown as deleted.
            links++;
            if ((isRobocopy == true) and (isDeleting == true) and (isPresent == true) and (isRealLink(entry) == true)) {
                removeFromTarget(present, inside);
            }
        } else if (isPresent == false) {
            countNew(entry);
        } else if (isRealDir(entry) == true) {
            if (isRealDir(present) == true) {
                compareDir(inside + entry.fileName() + "/");
            } else {
                // A file has to make way for a directory, even without deleting
                removeFromTarget(present, inside);
                countNew(entry);
            }
        } else if (isRealDir(present) == true) {
            // A directory makes way for a file only with deleting, otherwise the sync reports an error
            if (isDeleting == true) {
                removeFromTarget(present, inside);
            }
            countNew(entry);
        } else {
            compareFile(entry, present, inside + entry.fileName());
        }
    }

    if (isDeleting == false) {
        return;
    }
    for (const QFileInfo &entry : targetEntries) {
        if (onlyInTarget.contains(comparableName(entry)) == true) {
            removeFromTarget(entry, inside);
        }
    }
}

void SyncPreview::compareFile(const QFileInfo &file, const QFileInfo &present, QString name)
{
    // Rsync compares the time in whole seconds
    bool isSameTime = (file.lastModified().toSecsSinceEpoch() == present.lastModified().toSecsSinceEpoch());
    if ((isLink(present) == false) and (file.size() == present.size()) and (isSameTime == true)) {
        return;
    }
    overwritten++;
    noteTargetLink(present);
    if (DuplicateDirs::isNewer(present.lastModified(), file.lastModified()) == true) {
        newerInTarget++;
        addName(newerNames, name);
    }
}

void SyncPreview::countNew(const QFileInfo &entry)
{
    if (isStopped() == true) {
        return;
    }
    if (isLink(entry) == true) {
        links++;
    } else if (entry.isDir() == true) {
        if (entry.isReadable() == false) {
            unreadable++;
        }
        const QFileInfoList content = entriesOf(entry.filePath());
        for (const QFileInfo &inside : content) {
            countNew(inside);
        }
    } else if (entry.isFile() == true) {
        added.files++;
        added.size += entry.size();
    } else {
        links++;
    }
}

void SyncPreview::removeFromTarget(const QFileInfo &entry, QString inside)
{
    QString name = inside + entry.fileName();
    if (isRealDir(entry) == true) {
        name.append("/");
    }
    addName(deletedNames, name);
    countDeleted(entry);
}

void SyncPreview::noteTargetLink(const QFileInfo &entry)
{
    if (isRealLink(entry) == true) {
        addName(targetLinks, entry.filePath().mid(target.size()));
    }
}

void SyncPreview::countDeleted(const QFileInfo &entry)
{
    if (isStopped() == true) {
        return;
    }
    noteTargetLink(entry);
    if (isRealDir(entry) == true) {
        const QFileInfoList content = entriesOf(entry.filePath());
        for (const QFileInfo &inside : content) {
            countDeleted(inside);
        }
        return;
    }
    deleted.files++;
    if (isLink(entry) == false) {
        deleted.size += entry.size();
    }
}

QStringList SyncPreview::dangerousLinks() const
{
    if (isRobocopy == true) {
        return targetLinks;
    }
    return QStringList();
}

bool SyncPreview::isRisky() const
{
    return (newerInTarget > 0) or (deletedNames.isEmpty() == false);
}

QString SyncPreview::text() const
{
    QString space = "\n    ";
    QString result = tr("Source: %1").arg(source) + "\n" + tr("Target: %1").arg(target) + "\n";
    if (QDir(target).exists() == false) {
        result.append(tr("The target directory does not exist, it will be created.") + "\n");
    }

    result.append("\n" + tr("New: %Ln files (%1)", nullptr, added.files).arg(QLocale().formattedDataSize(added.size)));
    result.append("\n" + tr("Overwritten: %Ln files", nullptr, overwritten));
    if (newerInTarget > 0) {
        result.append("\n" + tr("%Ln of them are NEWER in the target and are replaced by older ones:", nullptr, newerInTarget));
        result.append(space + newerNames.join(space));
    }
    if ((isDeleting == true) or (deletedNames.isEmpty() == false)) {
        result.append("\n" + tr("Deleted in the target: %Ln files (%1)", nullptr, deleted.files).arg(QLocale().formattedDataSize(deleted.size)));
    }
    if (deletedNames.isEmpty() == false) {
        result.append(space + deletedNames.join(space));
    }
    if ((overwritten > 0) or (deletedNames.isEmpty() == false)) {
        result.append("\n\n" + tr("Overwritten and deleted files do not go to the trash."));
    }
    if (links > 0) {
        result.append("\n\n" + tr("%Ln links or special files of the source are not included here.", nullptr, links));
    }
    if (unreadable > 0) {
        result.append("\n\n" + tr("%Ln directories of the source cannot be read and are not included here.", nullptr, unreadable));
    }
    result.append("\n\n" + tr("Start the sync into this target directory?"));
    return result;
}
