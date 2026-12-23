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

#ifndef DIALOGDUPLICATEDIRS_H
#define DIALOGDUPLICATEDIRS_H

#include <QDialog>
#include <QFileDialog>
#include <QSettings>
#include <QTreeWidget>

#include "dialogerrormessage.h"
#include "duplicatedirs.h"

namespace Ui {
class DialogDuplicateDirs;
}

// Shows the result of DuplicateDirs, lets the user choose the directories to keep and saves
// the two lists. The top rows are the kept directories, below them are the others.
class DialogDuplicateDirs : public QDialog
{
    Q_OBJECT

public:
    explicit DialogDuplicateDirs(QWidget *parent = 0);
    ~DialogDuplicateDirs();

    void setLoadFile(QString suggestion);
    void setErrDB(DialogErrorMessage *err);
    void reject();

signals:
    void openResults(QString res);

private slots:
    void on_pushButtonLoadFile_clicked();
    void on_pushButtonKeepFile_clicked();
    void on_pushButtonDeleteFile_clicked();
    void on_lineEditLoadFile_textChanged(const QString &text);
    void on_pushButtonSearch_clicked();
    void on_pushButtonKeep_clicked();
    void on_pushButtonReference_clicked();
    void on_treeDirs_currentItemChanged(QTreeWidgetItem *current, QTreeWidgetItem *previous);
    void on_treeDirs_itemChanged(QTreeWidgetItem *item, int column);
    void on_buttonBox_accepted();

private:
    void clearResult();
    void compareGroups(QList<int> groups);
    void fillGroup(QTreeWidgetItem *top, int group);
    void showGroups(QList<int> groups);
    void showDifferences(QTreeWidgetItem *item);
    QTreeWidgetItem *duplicateGroup(int group, int number);
    QTreeWidgetItem *differenceRow(const DuplicateDirs::Difference &difference, int number, int kept);
    void showSummary();

    DialogErrorMessage *error;
    DuplicateDirs *dirs;
    // The decisions for the current input file
    PathConflicts conflicts;

    Ui::DialogDuplicateDirs *ui;
};

#endif // DIALOGDUPLICATEDIRS_H
