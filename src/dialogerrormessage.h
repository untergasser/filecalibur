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

#ifndef DIALOGERRORMESSAGE_H
#define DIALOGERRORMESSAGE_H

#include <QDialog>

namespace Ui {
class DialogErrorMessage;
}

class DialogErrorMessage : public QDialog
{
    Q_OBJECT
    
public:
    explicit DialogErrorMessage(QWidget *parent = 0);
    void setError(QString err);
    ~DialogErrorMessage();

    void newErr(QString err);
    void addLast(QString err);
    void addLast(int err);
    void checkForErrors();
    void report(QString err);
    void reportEmptyField();

private:
    Ui::DialogErrorMessage *ui;
    QStringList error;
    int shownErrors;
};

#endif // DIALOGERRORMESSAGE_H
