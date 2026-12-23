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

#include "filecopier.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryFile>

static const qint64 blockSize = 1024 * 1024;
// Files that are not equal mostly differ at the beginning
static const qint64 compareSize = 64 * 1024;
static const int progressSteps = 1000;

WorkProgress::WorkProgress(QString text, QString stopText, qint64 workSize, QWidget *parent) :
    dialog(text, stopText, 0, progressSteps, parent)
{
    total = qMax(workSize, qint64(1));
    done = 0;
    dialog.setWindowModality(Qt::ApplicationModal);
    dialog.setAutoReset(false);
    dialog.setAutoClose(false);
    dialog.setMinimumDuration(1000);
    dialog.setValue(0);
    sinceStart.start();
    sinceUpdate.start();
}

void WorkProgress::add(qint64 work)
{
    done += work;
}

void WorkProgress::setDone(qint64 work)
{
    done = work;
}

void WorkProgress::finish()
{
    dialog.hide();
}

bool WorkProgress::isStopped()
{
    if ((dialog.wasCanceled() == true) or (sinceUpdate.elapsed() < 100)) {
        return dialog.wasCanceled();
    }
    sinceUpdate.restart();
    if ((dialog.isVisible() == false) and (sinceStart.elapsed() > 1000)) {
        dialog.show();
    }
    // Without the window nothing would keep the user from starting something else in the meantime
    if (dialog.isVisible() == true) {
        dialog.setValue(static_cast<int>(qMin(done, total) * progressSteps / total));
        QCoreApplication::processEvents();
    }
    return dialog.wasCanceled();
}

// On these systems upper and lower case usually mean the same file
static QString comparableName(QString name)
{
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    return name.toLower();
#else
    return name;
#endif
}

// The number comes before the extension, for "archive.tar.gz" before both
static QString numberedName(QString name, int number)
{
    if (number < 2) {
        return name;
    }
    QString extension;
    int dot = static_cast<int>(name.lastIndexOf('.'));
    if (dot > 0) {
        extension = name.mid(dot);
        name.truncate(dot);
    }
    if ((name.size() > 4) and (name.endsWith(".tar", Qt::CaseInsensitive) == true)) {
        extension.prepend(name.right(4));
        name.chop(4);
    }
    return name + " (" + QString::number(number) + ")" + extension;
}

TargetNames::TargetNames(QString targetDir)
{
    folder = targetDir;
}

// Goes on to the first free number and remembers the files on the way
TargetNames::Taken &TargetNames::lookUp(QString name)
{
    Taken &taken = takenNames[comparableName(name)];
    bool isFree = false;
    while (isFree == false) {
        QString candidate = numberedName(name, taken.nextNumber);
        if (usedNames.contains(comparableName(candidate)) == true) {
            taken.nextNumber++;
            continue;
        }
        QFileInfo info(folder + candidate);
        if ((info.exists() == true) or (info.isSymLink() == true)) {
            // A link has no content of its own, it may even lead to the file that has to be copied
            if ((info.isFile() == true) and (info.isSymbolicLink() == false)) {
                taken.files.insert(info.size(), candidate);
            }
            taken.nextNumber++;
        } else {
            isFree = true;
        }
    }
    return taken;
}

QString TargetNames::freeName(QString name)
{
    return numberedName(name, lookUp(name).nextNumber);
}

QStringList TargetNames::withSize(QString name, qint64 size)
{
    return lookUp(name).files.values(size);
}

void TargetNames::use(QString name, QString usedName, qint64 size)
{
    usedNames.insert(comparableName(usedName));
    lookUp(name).files.insert(size, usedName);
}

// The files of a list are in few directories, and looking for links in a path is slow
bool TargetNames::isInDirectory(QString path)
{
    QString fileFolder = QFileInfo(path).path();
    if (knownFolders.contains(fileFolder) == false) {
        knownFolders.insert(fileFolder, QFileInfo(fileFolder) == QFileInfo(folder));
    }
    return knownFolders.value(fileFolder);
}

FileCopier::FileCopier(QString targetDir, WorkProgress *workProgress) :
    names(targetDir)
{
    folder = targetDir;
    progress = workProgress;
}

QString FileCopier::targetName() const
{
    return usedName;
}

QString FileCopier::errorText() const
{
    return problem;
}

FileCopier::Result FileCopier::fail(Result result, QString text)
{
    problem = text;
    return result;
}

QString FileCopier::whyNotCopy(QString path, qint64 size)
{
    QFileInfo info(path);
    // Only on Windows. Qt shows the size of the file behind a shortcut, so it never fits to the list.
    if (info.isShortcut() == true) {
        return tr("Copy Files: Not copied, Filecalibur cannot copy shortcuts (.lnk): ") + path;
    }
    if ((info.exists() == false) and (info.isSymLink() == false)) {
        return tr("Copy Files: Not copied, the file does not exist: ") + path;
    }
    if ((info.isFile() == false) or (info.isSymbolicLink() == true)) {
        return tr("Copy Files: Not copied, this is no regular file: ") + path;
    }
    if (info.size() != size) {
        return tr("Copy Files: Not copied, the file size differs from the list: ") + path;
    }
    return "";
}

FileCopier::Result FileCopier::copy(QString path, qint64 size)
{
    problem.clear();
    QString name = QFileInfo(path).fileName();
    if (names.isInDirectory(path) == true) {
        usedName = name;
        return SameFile;
    }
    const QStringList sameSize = names.withSize(name, size);
    for (const QString &candidate : sameSize) {
        if (hasSameContent(path, folder + candidate) == true) {
            usedName = candidate;
            return AlreadyThere;
        }
        if (progress->isStopped() == true) {
            return StoppedByUser;
        }
    }

    usedName = names.freeName(name);
    Result result = copyContent(path, size, folder + usedName);
    if (result == Copied) {
        names.use(name, usedName, size);
    }
    return result;
}

// Reads both files, equal size and date are not enough
bool FileCopier::hasSameContent(QString path, QString other)
{
    QFile first(path);
    QFile second(other);
    if ((first.open(QIODevice::ReadOnly) == false) or (second.open(QIODevice::ReadOnly) == false)) {
        return false;
    }
    bool isAtEnd = false;
    while (isAtEnd == false) {
        QByteArray block = first.read(compareSize);
        QByteArray otherBlock = second.read(compareSize);
        if ((block != otherBlock) or (progress->isStopped() == true)) {
            return false;
        }
        isAtEnd = block.isEmpty();
    }
    return (first.error() == QFileDevice::NoError) and (second.error() == QFileDevice::NoError);
}

// A nearly full disk still takes a part, only the next try tells the reason
static bool writeBlock(QFile &file, const QByteArray &block)
{
    qint64 written = 0;
    while (written < block.size()) {
        qint64 length = file.write(block.constData() + written, block.size() - written);
        if (length <= 0) {
            return false;
        }
        written += length;
    }
    return true;
}

static bool writeRest(QFile &file)
{
    return (file.flush() == true) or (file.flush() == true);
}

FileCopier::Result FileCopier::copyContent(QString path, qint64 size, QString target)
{
    QFile source(path);
    if (source.open(QIODevice::ReadOnly) == false) {
        return fail(NotCopied, tr("Copy Files: Not copied, error reading file: %1 (%2)").arg(path, source.errorString()));
    }
    // Is removed on its own as long as it does not have the right name
    QTemporaryFile copy(folder + "Filecalibur-XXXXXX.part");
    if (copy.open() == false) {
        return fail(TargetFailed, tr("Copy Files: Stopped, error writing to the directory: %1 (%2)").arg(folder, copy.errorString()));
    }

    qint64 copied = 0;
    QByteArray block = source.read(blockSize);
    while (block.isEmpty() == false) {
        if (writeBlock(copy, block) == false) {
            return fail(TargetFailed, tr("Copy Files: Stopped, error writing to the directory: %1 (%2)").arg(folder, copy.errorString()));
        }
        copied += block.size();
        progress->add(block.size());
        if (progress->isStopped() == true) {
            return StoppedByUser;
        }
        block = source.read(blockSize);
    }
    if (source.error() != QFileDevice::NoError) {
        return fail(NotCopied, tr("Copy Files: Not copied, error reading file: %1 (%2)").arg(path, source.errorString()));
    }
    if (writeRest(copy) == false) {
        return fail(TargetFailed, tr("Copy Files: Stopped, error writing to the directory: %1 (%2)").arg(folder, copy.errorString()));
    }
    if (copied != size) {
        return fail(NotCopied, tr("Copy Files: Not copied, the file size differs from the list: ") + path);
    }

    copy.setFileTime(QFileInfo(path).lastModified(), QFileDevice::FileModificationTime);
    copy.setPermissions(source.permissions());
    // Refuses to replace a file that has got this name in the meantime
    if (copy.rename(target) == false) {
        return fail(NotCopied, tr("Copy Files: Not copied, the file could not get its name: %1 (%2)").arg(target, copy.errorString()));
    }
    copy.setAutoRemove(false);
    if (QFileInfo(target).size() != size) {
        QFile::remove(target);
        return fail(TargetFailed, tr("Copy Files: Stopped, the new file is not complete: ") + target);
    }
    return Copied;
}
