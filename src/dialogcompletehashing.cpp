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

#include "dialogcompletehashing.h"
#include "ui_dialogcompletehashing.h"
#include "dialoghelper.h"
#include "dialogpathconflicts.h"
#include "collection.h"
#include "hashtypes.h"

#include <QSet>

// One of the two lists with its result
struct ComparedList
{
    QString fileName;
    // The lists to write, empty without one
    QString bothName;
    QString onlyName;

    PathConflicts conflicts;
    QSet<QByteArray> hashes;
    // Of the full paths, only compared and therefore saved short
    QSet<size_t> paths;

    // An error while reading, empty if all went well
    QString problem;
    CollectionReader input;
    CollectionWriter bothList;
    CollectionWriter onlyList;
    int filesInBoth = 0;
    int filesOnlyHere = 0;
    int emptyFiles = 0;
};

// All empty files have the same hash, but this does not make them equal. They are only counted.
static void readHashes(ComparedList &list, QString hashToUse)
{
    CollectionReader reader;
    reader.open(list.fileName);
    while (reader.readLine() == true) {
        if ((reader.isComment() == true) or (list.conflicts.isOutdated(reader) == true)) {
            continue;
        }
        if (reader.fileSize() == 0) {
            list.emptyFiles++;
            continue;
        }
        list.hashes.insert(reader.hash(hashToUse));
        if (isFullPath(reader.path()) == true) {
            list.paths.insert(qHash(comparablePath(reader.path())));
        }
    }
    list.problem = reader.errorText();
}

static void writeTo(CollectionWriter &output, QString name, QByteArray line)
{
    if (name.isEmpty() == false) {
        output.writeLine(line);
    }
}

// Returns how many files are in both lists with the same path
static int splitList(ComparedList &list, const ComparedList &other, QString hashToUse)
{
    int samePaths = 0;
    list.input.open(list.fileName);
    if (list.bothName.isEmpty() == false) {
        list.bothList.open(list.bothName, list.input);
    }
    if (list.onlyName.isEmpty() == false) {
        list.onlyList.open(list.onlyName, list.input);
    }
    while (list.input.readLine() == true) {
        QByteArray line = list.input.line();
        if (list.input.isComment() == true) {
            writeTo(list.bothList, list.bothName, line);
            writeTo(list.onlyList, list.onlyName, line);
            continue;
        }
        if ((list.conflicts.isOutdated(list.input) == true) or (list.input.fileSize() == 0)) {
            continue;
        }
        if (other.hashes.contains(list.input.hash(hashToUse)) == true) {
            list.filesInBoth++;
            writeTo(list.bothList, list.bothName, line);
            if (other.paths.contains(qHash(comparablePath(list.input.path()))) == true) {
                samePaths++;
            }
        } else {
            list.filesOnlyHere++;
            writeTo(list.onlyList, list.onlyName, line);
        }
    }
    if (list.problem.isEmpty() == true) {
        list.problem = list.input.errorText();
    }
    return samePaths;
}

DialogCompleteHashing::DialogCompleteHashing(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogCompleteHashing)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogCompleteHashing::~DialogCompleteHashing()
{
    delete ui;
}

void DialogCompleteHashing::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogCompleteHashing::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogCompleteHashing::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogCompleteHashing::on_pushButtonLoadFile_2_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile_2, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogCompleteHashing::chooseOutput(QLineEdit *field)
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(field, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogCompleteHashing::on_pushButtonBothA_clicked()
{
    chooseOutput(ui->lineEditBothA);
}

void DialogCompleteHashing::on_pushButtonBothB_clicked()
{
    chooseOutput(ui->lineEditBothB);
}

void DialogCompleteHashing::on_pushButtonOnlyA_clicked()
{
    chooseOutput(ui->lineEditOnlyA);
}

void DialogCompleteHashing::on_pushButtonOnlyB_clicked()
{
    chooseOutput(ui->lineEditOnlyB);
}

void DialogCompleteHashing::on_lineEditLoadFile_textChanged(const QString &)
{
    showHashes(ui->comboHash, QStringList() << ui->lineEditLoadFile->text() << ui->lineEditLoadFile_2->text());
}

void DialogCompleteHashing::on_lineEditLoadFile_2_textChanged(const QString &)
{
    showHashes(ui->comboHash, QStringList() << ui->lineEditLoadFile->text() << ui->lineEditLoadFile_2->text());
}

// No two lists with the same name, and no existing file without a question
bool DialogCompleteHashing::areOutputsAllowed()
{
    const QList<QLineEdit *> fields = {ui->lineEditBothA, ui->lineEditBothB, ui->lineEditOnlyA, ui->lineEditOnlyB};
    for (int i = 0; i < fields.size(); i++) {
        for (int j = i + 1; j < fields.size(); j++) {
            bool isUsed = (fields.at(i)->text().isEmpty() == false) and (fields.at(j)->text().isEmpty() == false);
            if ((isUsed == true) and (isSameTarget(fields.at(i)->text(), fields.at(j)->text()) == true)) {
                error->report(tr("Complete Hashing: Two lists have the same file name: ") + fields.at(j)->text());
                return false;
            }
        }
    }
    for (QLineEdit *field : fields) {
        if (mayOverwrite(field, this->parentWidget()) == false) {
            return false;
        }
    }
    return true;
}

QString DialogCompleteHashing::resultText(QString hashToUse, const ComparedList &listA, const ComparedList &listB) const
{
    QStringList text;
    text << tr("Complete Hashing with %1:").arg(hashLabel(hashToUse));
    text << tr("In both: %Ln files from A", nullptr, listA.filesInBoth);
    text << tr("In both: %Ln files from B", nullptr, listB.filesInBoth);
    text << tr("Only in A: %Ln files", nullptr, listA.filesOnlyHere);
    text << tr("Only in B: %Ln files", nullptr, listB.filesOnlyHere);
    if (listA.emptyFiles > 0) {
        text << tr("Not compared: %Ln empty files from A", nullptr, listA.emptyFiles);
    }
    if (listB.emptyFiles > 0) {
        text << tr("Not compared: %Ln empty files from B", nullptr, listB.emptyFiles);
    }
    return text.join("\n");
}

void DialogCompleteHashing::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() || ui->lineEditLoadFile_2->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }
    if (isSameFile(ui->lineEditLoadFile->text(), ui->lineEditLoadFile_2->text()) == true) {
        error->report(tr("Complete Hashing: File A and File B are the same file."));
        return;
    }
    if (areOutputsAllowed() == false) {
        return;
    }

    ComparedList listA;
    ComparedList listB;
    listA.fileName = ui->lineEditLoadFile->text();
    listA.bothName = ui->lineEditBothA->text();
    listA.onlyName = ui->lineEditOnlyA->text();
    listB.fileName = ui->lineEditLoadFile_2->text();
    listB.bothName = ui->lineEditBothB->text();
    listB.onlyName = ui->lineEditOnlyB->text();

    QString hashToUse = ui->comboHash->currentData().toString();
    for (const ComparedList *list : {&listA, &listB}) {
        CollectionReader reader;
        reader.open(list->fileName);
        if (reader.errorText().isEmpty() == false) {
            error->report(tr("Complete Hashing: ") + reader.errorText());
            return;
        }
        if (reader.hasHash(hashToUse) == false) {
            error->report(tr("Complete Hashing: The two lists have no hash in common."));
            return;
        }
    }

    // Each list alone, both can have the same file with another content
    if (DialogPathConflicts::solve(listA.conflicts, QStringList() << listA.fileName, QStringList() << tr("File A"), this->parentWidget()) == false) {
        return;
    }
    if (DialogPathConflicts::solve(listB.conflicts, QStringList() << listB.fileName, QStringList() << tr("File B"), this->parentWidget()) == false) {
        return;
    }

    readHashes(listA, hashToUse);
    readHashes(listB, hashToUse);
    int samePaths = splitList(listA, listB, hashToUse);
    splitList(listB, listA, hashToUse);
    for (const ComparedList *list : {&listA, &listB}) {
        if (list->problem.isEmpty() == false) {
            error->report(tr("Complete Hashing: ") + list->problem);
            return;
        }
    }

    // First everything is written to the disk, then all lists get their names
    struct Output
    {
        QString name;
        CollectionWriter *list;
        const CollectionReader *input;
    };
    const QList<Output> allOutputs = {{listA.bothName, &listA.bothList, &listA.input}, {listB.bothName, &listB.bothList, &listB.input},
                                      {listA.onlyName, &listA.onlyList, &listA.input}, {listB.onlyName, &listB.onlyList, &listB.input}};
    QList<Output> outputs;
    for (const Output &output : allOutputs) {
        if (output.name.isEmpty() == false) {
            outputs << output;
        }
    }
    for (const Output &output : outputs) {
        if (output.list->flush() == false) {
            error->report(tr("Complete Hashing: ") + output.list->errorText());
            return;
        }
    }
    for (const Output &output : outputs) {
        if (output.list->finish(*output.input) == false) {
            error->report(tr("Complete Hashing: ") + output.list->errorText());
            return;
        }
    }

    error->newErr(resultText(hashToUse, listA, listB));
    bool isBothSaved = (listA.bothName.isEmpty() == false) or (listB.bothName.isEmpty() == false);
    if ((isBothSaved == true) and (samePaths > 0)) {
        error->newErr(tr("Complete Hashing: %n files are listed in File A and File B with the same path. "
                         "They are the same files, not duplicates. If you delete them based on this result, their content can be lost.",
                         nullptr, samePaths));
    }
    error->checkForErrors();
    if (outputs.isEmpty() == false) {
        QSettings settings("A. Untergasser", "Filecalibur");
        settings.setValue("dataPlace", outputs.last().name);
    }
    for (const Output &output : outputs) {
        emit openResults(output.name);
    }
}
