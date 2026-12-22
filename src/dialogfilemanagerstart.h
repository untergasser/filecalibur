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

#ifndef DIALOGFILEMANAGERSTART_H
#define DIALOGFILEMANAGERSTART_H

#include <QDialog>
#include <QFileDialog>
#include <QSettings>

#include "dialogerrormessage.h"

namespace Ui {
class DialogFileManagerStart;
}

// Reads the plus list and the minus list and opens DialogFileManager with them
class DialogFileManagerStart : public QDialog
{
    Q_OBJECT

public:
    explicit DialogFileManagerStart(QWidget *parent = 0);
    ~DialogFileManagerStart();

    void setLoadFile(QString suggestion);
    void setErrDB(DialogErrorMessage *err);

private slots:
    void on_pushButtonLoadFile_clicked();
    void on_pushButtonLoadFile_2_clicked();
    void on_lineEditLoadFile_textChanged(const QString &text);
    void on_lineEditLoadFile_2_textChanged(const QString &text);
    void on_buttonBox_accepted();

private:
    DialogErrorMessage *error;

    Ui::DialogFileManagerStart *ui;
};

#endif // DIALOGFILEMANAGERSTART_H
