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

#include "dialogrsync.h"
#include "ui_dialogrsync.h"
#include "dialoghelper.h"
#include "syncpreview.h"

#include <QDir>
#include <QMessageBox>

static QString realFolder(QString folder)
{
    QString real = QDir(folder).canonicalPath();
    if (real.isEmpty() == true) {
        real = QDir::cleanPath(QDir(folder).absolutePath());
    }
#ifdef Q_OS_WIN
    real = real.toLower();
#endif
    if (real.endsWith("/") == false) {
        real.append("/");
    }
    return real;
}

static bool isEmptyFolder(QString folder)
{
    QDir dir(folder);
    if (dir.exists() == false) {
        return false;
    }
    return dir.entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot).isEmpty();
}

// The entries of comboOutput in their order
enum OutputLevel {
    SummaryOnly = 0,
    ChangedFiles = 1,
    AllFiles = 2
};

// How much robocopy or rsync report, never what they copy or delete
static QStringList outputOptions(int level, bool percent)
{
    QStringList options;
#ifdef Q_OS_WIN
    if (level == SummaryOnly) {
        options << "/NFL";
        options << "/NDL";
    } else if (level == AllFiles) {
        options << "/V";
    } else {
        // New and deleted directories are still listed
        options << "/NDL";
        options << "/FP";
    }
    if ((level == SummaryOnly) or (percent == false)) {
        options << "/NP";
    }
#else
    if (level == SummaryOnly) {
        options << "--stats";
    } else if (level == AllFiles) {
        options << "-vv";
    } else {
        options << "-v";
    }
    if ((level != SummaryOnly) and (percent == true)) {
        options << "--progress";
    }
#endif
    return options;
}

DialogRsync::DialogRsync(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogRsync)
{
    ui->setupUi(this);

    QSettings settings("A. Untergasser", "Filecalibur");
    ui->comboOutput->setCurrentIndex(settings.value("syncOutput", ChangedFiles).toInt());
    ui->checkPercent->setChecked(settings.value("syncPercent", false).toBool());
}

DialogRsync::~DialogRsync()
{
    delete ui;
}

void DialogRsync::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogRsync::on_pushButtonDirSource_clicked()
{
    setChosen(ui->lineEditPathSource, QFileDialog::getExistingDirectory
                    (this, tr("Select Source Directory"), ".", QFileDialog::ShowDirsOnly));
}

void DialogRsync::on_pushButtonDirTarget_clicked()
{
    setChosen(ui->lineEditPathTarget, QFileDialog::getExistingDirectory
                    (this, tr("Select Target Directory"), ".", QFileDialog::ShowDirsOnly));
}

void DialogRsync::on_comboOutput_currentIndexChanged(int index)
{
    ui->checkPercent->setEnabled(index != SummaryOnly);
}

void DialogRsync::on_buttonBox_accepted()
{
    if (ui->lineEditPathSource->text().isEmpty() || ui->lineEditPathTarget->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }

    QStringList command;
    QString source = ui->lineEditPathSource->text();
    QString target = ui->lineEditPathTarget->text();

    QString realSource = realFolder(source);
    QString realTarget = realFolder(target);
    if ((realSource.startsWith(realTarget) == true) or (realTarget.startsWith(realSource) == true)) {
        error->report(tr("Sync: Source and target are the same directory or one is inside the other."));
        return;
    }
    if (QDir(source).exists() == false) {
        error->report(tr("Sync: The source directory does not exist: ") + source);
        return;
    }
    if ((ui->checkDelete->isChecked() == true) and (isEmptyFolder(source) == true)) {
        error->report(tr("Sync: The source directory is empty. Deleting the files that are not in the source would empty the target."));
        return;
    }

    // The command is also shown for use in scripts, they start in other directories
    source = QDir::current().absoluteFilePath(source);
    target = QDir::current().absoluteFilePath(target);

    // Nothing starts before the user has seen what happens in the target
    SyncPreview preview(source, target, ui->checkDelete->isChecked());
    if (preview.compare(this) == false) {
        return;
    }
    if (preview.dangerousLinks().isEmpty() == false) {
        error->report(tr("Sync: Nothing was started. The target contains links, and robocopy could overwrite or delete the files behind them. Remove these links first:")
                      + "\n" + preview.dangerousLinks().join("\n"));
        return;
    }
    QMessageBox::Icon icon = QMessageBox::Question;
    if (preview.isRisky() == true) {
        icon = QMessageBox::Warning;
    }
    QMessageBox question(icon, tr("Sync Directories"), preview.text(), QMessageBox::Yes | QMessageBox::No, this);
    question.setDefaultButton(QMessageBox::No);
    if (question.exec() != QMessageBox::Yes) {
        return;
    }

    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("syncOutput", ui->comboOutput->currentIndex());
    settings.setValue("syncPercent", ui->checkPercent->isChecked());

#ifdef Q_OS_WIN
    // Robocopy takes a network path with slashes for an option
    command << QDir::toNativeSeparators(QDir::cleanPath(source));
    command << QDir::toNativeSeparators(QDir::cleanPath(target));
    command << "/E";
    if (ui->checkDelete->isChecked() == true) {
        command << "/PURGE";
    }
    // Leaves out links as rsync does, otherwise the files behind them would be copied
    command << "/XJ";
    command << "/COPY:DAT";
    command << "/DCOPY:DAT";
    command << "/R:3";
    command << "/W:3";
    command << outputOptions(ui->comboOutput->currentIndex(), ui->checkPercent->isChecked());
#else
    command << "-rt";
    command << outputOptions(ui->comboOutput->currentIndex(), ui->checkPercent->isChecked());
    if (ui->checkDelete->isChecked() == true) {
        command << "--delete";
    }
    if (source.endsWith("/") == false) {
        // With the slash the content is copied into the target as robocopy does, not the directory itself
        source.append("/");
    }
    command << source;
    command << target;
#endif

    DialogRunRsync *runRsync = new DialogRunRsync();
    runRsync->setErrDB(error);
    runRsync->setCommand(command);
    runRsync->show();
    runRsync->runRsync();
}
