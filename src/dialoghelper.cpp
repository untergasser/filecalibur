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

#include "dialoghelper.h"
#include "collection.h"
#include "hashtypes.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>

void setChosen(QLineEdit *field, QString chosen)
{
    if (chosen.isEmpty() == false) {
        field->setText(chosen);
        field->setProperty("chosen", chosen);
    }
}

bool mayOverwrite(QLineEdit *field, QWidget *parent)
{
    QString name = field->text();
    bool isAsked = (field->property("chosen").toString() == name);
    if ((isAsked == true) or (QFileInfo(name).isFile() == false)) {
        return true;
    }
    QString title = QCoreApplication::translate("DialogHelper", "Overwrite File");
    QString question = QCoreApplication::translate("DialogHelper", "This file already exists:\n\n%1\n\nOverwrite it?").arg(name);
    QMessageBox::StandardButton answer = QMessageBox::question(parent, title, question,
                                                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    return answer == QMessageBox::Yes;
}

bool mayDiscardDecisions(QWidget *parent)
{
    QString title = QCoreApplication::translate("DialogHelper", "Unsaved Decisions");
    QString question = QCoreApplication::translate("DialogHelper", "Your decisions are not saved yet and will be lost.\n\nContinue anyway?");
    QMessageBox::StandardButton answer = QMessageBox::question(parent, title, question,
                                                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    return answer == QMessageBox::Yes;
}

void showHashes(QComboBox *box, QStringList fileNames)
{
    QStringList names;
    bool isFirst = true;
    for (const QString &fileName : fileNames) {
        CollectionReader list;
        if ((fileName.isEmpty() == true) or (list.open(fileName) == false)) {
            continue;
        }
        if (isFirst == true) {
            names = list.hashNames();
            isFirst = false;
            continue;
        }
        QStringList common;
        for (const QString &name : names) {
            if (list.hasHash(name) == true) {
                common << name;
            }
        }
        names = common;
    }

    QString chosen = box->currentData().toString();
    box->clear();
    for (const QString &name : names) {
        box->addItem(hashLabel(name), name);
    }
    if (names.contains(chosen) == false) {
        chosen = "sha1";
    }
    if (names.contains(chosen) == true) {
        box->setCurrentIndex(box->findData(chosen));
    }
}

bool isSameTarget(QString first, QString second)
{
    QString firstPath = QDir::cleanPath(QFileInfo(first).absoluteFilePath());
    QString secondPath = QDir::cleanPath(QFileInfo(second).absoluteFilePath());
    return (isSameFile(first, second) == true) or (firstPath.compare(secondPath, Qt::CaseInsensitive) == 0);
}
