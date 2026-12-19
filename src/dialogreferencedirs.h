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

#ifndef DIALOGREFERENCEDIRS_H
#define DIALOGREFERENCEDIRS_H

#include <QDialog>
#include <QHash>
#include <QTimer>
#include <QTreeWidget>

#include "duplicatedirs.h"

namespace Ui {
class DialogReferenceDirs;
}

// Shows which directories would be kept instead, if those in the reference directories are
// preferred. Nothing is changed here, the caller takes over the result after OK.
class DialogReferenceDirs : public QDialog
{
    Q_OBJECT

public:
    explicit DialogReferenceDirs(DuplicateDirs *found, QWidget *parent = 0);
    ~DialogReferenceDirs();

    // The directory to keep in this group, also if it is the same as now
    int newChoice(int group) const;
    QList<int> references() const;

private slots:
    void on_treeReferences_itemChanged(QTreeWidgetItem *item, int column);
    void on_radioAll_toggled(bool checked);
    void showChanges();

private:
    QTreeWidgetItem *itemOfDir(int dir);
    bool isTicked(int number) const;

    DuplicateDirs *dirs;
    QHash<int, QTreeWidgetItem *> items;
    // Ticking a directory ticks everything inside, the changes are shown once after all of them
    QTimer waitForTicks;

    Ui::DialogReferenceDirs *ui;
};

#endif // DIALOGREFERENCEDIRS_H
