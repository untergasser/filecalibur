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

#include "dialogfindfiles.h"
#include "ui_dialogfindfiles.h"
#include "dialoghelper.h"
#include "collection.h"

#include <QRegularExpression>

DialogFindFiles::DialogFindFiles(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogFindFiles)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogFindFiles::~DialogFindFiles()
{
    delete ui;
}

void DialogFindFiles::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogFindFiles::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogFindFiles::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogFindFiles::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogFindFiles::on_buttonBox_accepted()
{
    QString name = ui->lineEditName->text();
    if (ui->lineEditLoadFile->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty() || name.isEmpty()) {
        error->reportEmptyField();
        return;
    }

    // The same name can be stored in two Unicode forms, the Mac does this
    name = name.normalized(QString::NormalizationForm_C);
    bool matchCase = ui->checkBoxCase->isChecked();
    bool useExpression = ui->checkBoxRegex->isChecked();

    // Like a plain name, the expression has to describe the whole name
    QRegularExpression pattern;
    if (useExpression == true) {
        QRegularExpression::PatternOptions options = QRegularExpression::UseUnicodePropertiesOption;
        if (matchCase == false) {
            options |= QRegularExpression::CaseInsensitiveOption;
        }
        pattern.setPattern(QRegularExpression::anchoredPattern(name));
        pattern.setPatternOptions(options);
        if (pattern.isValid() == false) {
            error->report(tr("Find Files: The regular expression is not valid: ") + pattern.errorString());
            return;
        }
    }
    Qt::CaseSensitivity sensitivity = Qt::CaseInsensitive;
    if (matchCase == true) {
        sensitivity = Qt::CaseSensitive;
    }

    if (mayOverwrite(ui->lineEditSaveFile, this->parentWidget()) == false) {
        return;
    }

    CollectionReader input;
    CollectionWriter output;
    input.open(ui->lineEditLoadFile->text());
    output.open(ui->lineEditSaveFile->text(), input);

    while (input.readLine() == true) {
        if (input.isComment() == true) {
            output.writeLine(input.line());
            continue;
        }
        QString fileName = collectionText(input.path());
        int dirLast = qMax(fileName.lastIndexOf('/'), fileName.lastIndexOf('\\'));
        fileName.remove(0, dirLast + 1);
        fileName = fileName.normalized(QString::NormalizationForm_C);

        bool isFound = false;
        if (useExpression == true) {
            isFound = pattern.match(fileName).hasMatch();
        } else {
            isFound = (fileName.compare(name, sensitivity) == 0);
        }
        if (isFound == true) {
            output.writeLine(input.line());
        }
    }

    if (output.finish(input) == false) {
        error->report(tr("Find Files: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}
