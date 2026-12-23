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

#ifndef SYNCPREVIEW_H
#define SYNCPREVIEW_H

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QProgressDialog>
#include <QString>
#include <QStringList>

// Compares source and target by size and date like rsync and robocopy, to show before a sync
// what it will copy, overwrite and delete. Changes nothing.
class SyncPreview
{
    Q_DECLARE_TR_FUNCTIONS(SyncPreview)

public:
    // Both as full paths
    SyncPreview(QString sourceDir, QString targetDir, bool withDelete);

    // False if the user stopped it
    bool compare(QWidget *parent);
    // The first links in the target that robocopy would go through, to change or delete the files
    // behind them outside of the target. Always empty for rsync, it only replaces the link itself.
    QStringList dangerousLinks() const;
    // True if files are deleted or replaced by older ones
    bool isRisky() const;
    QString text() const;

private:
    struct Count
    {
        int files = 0;
        qint64 size = 0;
    };

    bool isStopped();
    void compareDir(QString inside);
    void compareFile(const QFileInfo &file, const QFileInfo &present, QString name);
    void countNew(const QFileInfo &entry);
    void countDeleted(const QFileInfo &entry);
    void noteTargetLink(const QFileInfo &entry);
    void removeFromTarget(const QFileInfo &entry, QString inside);

    QString source;
    QString target;
    bool isDeleting;

    Count added;
    Count deleted;
    int overwritten;
    int newerInTarget;
    // Only the first ones
    QStringList newerNames;
    QStringList deletedNames;
    QStringList targetLinks;
    int links;
    int unreadable;

    QProgressDialog *progress;
    QElapsedTimer sinceUpdate;
    int seen;
    bool stopped;
};

#endif // SYNCPREVIEW_H
