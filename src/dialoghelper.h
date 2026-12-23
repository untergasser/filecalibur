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

#ifndef DIALOGHELPER_H
#define DIALOGHELPER_H

#include <QComboBox>
#include <QLineEdit>
#include <QString>
#include <QStringList>

// Shows the chosen file or folder, after a canceled choice the field stays as it is
void setChosen(QLineEdit *field, QString chosen);

// For the name of a file that will be written. If the file exists, the user has to agree. This is not
// asked again if the name was chosen with setChosen(), because the dialog for new files has asked.
bool mayOverwrite(QLineEdit *field, QWidget *parent);

// Asks before unsaved decisions are lost, because the window closes or searches again
bool mayDiscardDecisions(QWidget *parent);

// Offers only the hashes that all these lists have, the choice stays if it is still possible.
// Files that are no lists are ignored here.
void showHashes(QComboBox *box, QStringList fileNames);

// For two lists that are written at once. The files do not have to exist yet.
// Case is ignored, because it does not matter on Windows.
bool isSameTarget(QString first, QString second);

#endif // DIALOGHELPER_H
