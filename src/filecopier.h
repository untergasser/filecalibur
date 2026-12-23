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

#ifndef FILECOPIER_H
#define FILECOPIER_H

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QHash>
#include <QMultiHash>
#include <QProgressDialog>
#include <QSet>
#include <QString>
#include <QStringList>

// Shows how much of the work is done and tells if the user stopped it. The window appears after a
// second and also reacts while a single large file is copied.
class WorkProgress
{
public:
    WorkProgress(QString text, QString stopText, qint64 workSize, QWidget *parent);

    void add(qint64 work);
    void setDone(qint64 work);
    bool isStopped();
    // Closes the window
    void finish();

private:
    QProgressDialog dialog;
    QElapsedTimer sinceStart;
    QElapsedTimer sinceUpdate;
    qint64 total;
    qint64 done;
};

// Finds free names in a directory. If "foto.jpg" is taken, it tries "foto (2).jpg", "foto (3).jpg" ...
class TargetNames
{
public:
    // The directory ends with a slash
    explicit TargetNames(QString targetDir);

    QString freeName(QString name);
    // The files with this name, with or without a number, that could have the same content
    QStringList withSize(QString name, qint64 size);
    // The free name is used now, the file itself does not have to exist
    void use(QString name, QString usedName, qint64 size);
    // The file itself is in the directory, however its path is written
    bool isInDirectory(QString path);

private:
    struct Taken
    {
        int nextNumber = 1;
        QMultiHash<qint64, QString> files;
    };

    Taken &lookUp(QString name);

    QString folder;
    QHash<QString, Taken> takenNames;
    QSet<QString> usedNames;
    // The directories of the files, true for the one of this class
    QHash<QString, bool> knownFolders;
};

// Copies files into one directory and never overwrites anything there. A file gets its name only when
// it is complete. If the directory has a file with the same name and content, nothing is copied.
class FileCopier
{
    Q_DECLARE_TR_FUNCTIONS(FileCopier)

public:
    enum Result {
        Copied,
        // There is another file with the same name and content
        AlreadyThere,
        // The file itself is in the directory, there is no other one
        SameFile,
        NotCopied,
        StoppedByUser,
        // The directory cannot be written, for example because the disk is full
        TargetFailed
    };

    FileCopier(QString targetDir, WorkProgress *workProgress);

    // The size is the one from the list. An empty text if the file can be copied.
    static QString whyNotCopy(QString path, qint64 size);

    Result copy(QString path, qint64 size);
    // The name in the directory after Copied, AlreadyThere and SameFile
    QString targetName() const;
    // The reason after NotCopied and TargetFailed
    QString errorText() const;

private:
    bool hasSameContent(QString path, QString other);
    Result copyContent(QString path, qint64 size, QString target);
    Result fail(Result result, QString text);

    QString folder;
    TargetNames names;
    WorkProgress *progress;
    QString usedName;
    QString problem;
};

#endif // FILECOPIER_H
