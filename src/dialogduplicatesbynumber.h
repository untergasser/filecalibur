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

#ifndef DIALOGDUPLICATESBYNUMBER_H
#define DIALOGDUPLICATESBYNUMBER_H

#include <QDialog>
#include <QFileDialog>
#include <QSettings>
#include <QTreeWidget>

#include "dialogerrormessage.h"
#include "duplicatesbynumber.h"

namespace Ui {
class DialogDuplicatesByNumber;
}

// Shows the groups of DuplicatesByNumber, lets the user choose the copies to delete and saves
// the two lists. The top rows are the groups, below them are their files. A group that is
// done is hidden, Undo shows it again.
class DialogDuplicatesByNumber : public QDialog
{
    Q_OBJECT

public:
    explicit DialogDuplicatesByNumber(QWidget *parent = 0);
    ~DialogDuplicatesByNumber();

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
    void on_pushButtonKeepOnly_clicked();
    void on_pushButtonKeepThis_clicked();
    void on_pushButtonDeleteThis_clicked();
    void on_pushButtonUndo_clicked();
    void on_treeGroups_currentItemChanged(QTreeWidgetItem *current, QTreeWidgetItem *previous);
    void on_buttonBox_accepted();

private:
    // True if there are no unsaved decisions or the user agrees to lose them
    bool isDiscardAllowed();
    void clearResult();
    void showGroups();
    QString stateText(DuplicatesByNumber::State state) const;
    int statusColumn() const;
    // -1 if no file is selected
    int currentFile() const;
    QTreeWidgetItem *rowOf(int file) const;
    // Shows the changed group and selects the next file to decide
    void showChange(int file);
    void showButtons();
    void showSummary();

    DialogErrorMessage *error;
    DuplicatesByNumber *duplicates;
    // The decisions for the current input file
    PathConflicts conflicts;

    Ui::DialogDuplicatesByNumber *ui;
};

#endif // DIALOGDUPLICATESBYNUMBER_H
