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

#ifndef DIALOGCOMPLETEHASHING_H
#define DIALOGCOMPLETEHASHING_H

#include <QDialog>
#include <QFileDialog>
#include <QLineEdit>
#include <QSettings>

#include "dialogerrormessage.h"

namespace Ui {
class DialogCompleteHashing;
}

struct ComparedList;

// Compares two lists only by the hashes. The number of files is always shown, the lists with these
// files are only written if the user gives them a name.
class DialogCompleteHashing : public QDialog
{
    Q_OBJECT
    
public:
    explicit DialogCompleteHashing(QWidget *parent = 0);
    ~DialogCompleteHashing();
    
    void setLoadFile(QString suggestion);
    void setErrDB(DialogErrorMessage *err);

signals:
    void openResults(QString res);

private slots:
    void on_pushButtonLoadFile_clicked();
    void on_pushButtonLoadFile_2_clicked();
    void on_pushButtonBothA_clicked();
    void on_pushButtonBothB_clicked();
    void on_pushButtonOnlyA_clicked();
    void on_pushButtonOnlyB_clicked();
    void on_lineEditLoadFile_textChanged(const QString &text);
    void on_lineEditLoadFile_2_textChanged(const QString &text);
    void on_buttonBox_accepted();

private:
    void chooseOutput(QLineEdit *field);
    bool areOutputsAllowed();
    QString resultText(QString hashToUse, const ComparedList &listA, const ComparedList &listB) const;

    DialogErrorMessage *error;

    Ui::DialogCompleteHashing *ui;
};

#endif // DIALOGCOMPLETEHASHING_H
