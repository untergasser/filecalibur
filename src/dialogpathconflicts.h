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

#ifndef DIALOGPATHCONFLICTS_H
#define DIALOGPATHCONFLICTS_H

#include <QDialog>
#include <QStringList>
#include <QTreeWidget>

#include "pathconflicts.h"

namespace Ui {
class DialogPathConflicts;
}

// The user decides which entry is valid if a path is listed with different contents
class DialogPathConflicts : public QDialog
{
    Q_OBJECT

public:
    explicit DialogPathConflicts(PathConflicts *found, QWidget *parent = 0);
    ~DialogPathConflicts();

    // Looks for conflicts in the lists and only asks if there are any without a decision. With several
    // lists their names are shown. False after Cancel. Errors in a list have to be reported by the caller.
    static bool solve(PathConflicts &conflicts, QStringList fileNames, QStringList listNames, QWidget *parent);

private slots:
    void on_treeConflicts_itemChanged(QTreeWidgetItem *item, int column);
    void on_pushButtonFirst_clicked();
    void on_pushButtonLast_clicked();
    void on_pushButtonDisk_clicked();

private:
    void readDisk();
    void choose(int number, int entry);
    void showOpen();

    PathConflicts *conflicts;
    // The size of the files on the disk, -1 if it is not known
    QList<qint64> diskSizes;

    Ui::DialogPathConflicts *ui;
};

#endif // DIALOGPATHCONFLICTS_H
