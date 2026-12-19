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

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "collection.h"

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    programVersion = "Version 0.8.1";

    ui->setupUi(this);

    hashdeep_saveFile  = "";
    hashdeep_killed    = false;
    hashdeep_writeError = false;
    table_used         = false;

    error = new DialogErrorMessage(this);

    connect(&hashdeep_bin, SIGNAL(readyReadStandardError()), this, SLOT(hashDeepUpdateError()));
    connect(&hashdeep_bin, SIGNAL(readyReadStandardOutput()), this, SLOT(hashDeepUpdateList()));
    connect(&hashdeep_bin, SIGNAL(finished(int,QProcess::ExitStatus)), this, SLOT(hashDeepFinished(int,QProcess::ExitStatus)));
    connect(&hashdeep_bin, SIGNAL(errorOccurred(QProcess::ProcessError)), this, SLOT(hashDeepError(QProcess::ProcessError)));

    QSettings settings("A. Untergasser", "Filecalibur");
    int setup = settings.value("Initial Setup").toInt();
    if (setup != 1) {
        settings.setValue("Initial Setup", 1);
        on_actionSettings_triggered();
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}


void MainWindow::on_actionSettings_triggered()
{
    options = new DialogOptions(this);
    options->show();
}

void MainWindow::run_hashdeep(QStringList command, QString saFi)
{
    if (hashdeep_bin.state() != QProcess::NotRunning) {
        error->report(tr("HashDeep is still running in this window, the new run was not started."));
        return;
    }

    // hashdeep_saveFile stays the file shown in this window
    hashdeep_resultFile = saFi;
    hashdeep_folder = command.last();
    hashdeep_trashFiles = 0;
    hashdeep_killed = false;
    hashdeep_writeError = false;

    // An incomplete list looks like a complete one, so it gets its name only at the end.
    // Hashdeep does not notice a full disk, therefore the list is written here.
    hashdeep_partFile.setFileName(hashdeep_resultFile + ".part");
    if (hashdeep_partFile.open(QIODevice::WriteOnly) == false) {
        error->report(tr("Error opening file for writing: ") + hashdeep_partFile.fileName() + " (" + hashdeep_partFile.errorString() + ")");
        return;
    }

    QSettings settings("A. Untergasser", "Filecalibur");
    QString hashDeep_binPath = settings.value("hashdeep").toString();

    // Needed before the start, which can already report an error
    hashRun = new DialogRunHashDeep(this);
    hashRun->show();

    hashdeep_bin.start(hashDeep_binPath, command);
    hashdeep_bin.closeWriteChannel();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (hashdeep_bin.state() != QProcess::NotRunning) {
        error->report(tr("HashDeep is still running in this window. Wait until it is finished or stop it."));
        event->ignore();
        return;
    }
    event->accept();
}

void MainWindow::killHashDeep()
{
    hashdeep_killed = true;
    hashdeep_bin.kill();
}

void MainWindow::hashDeepUpdateError()
{
    QByteArray newData = hashdeep_bin.readAllStandardError();
    error->newErr(tr("HashDeep reported an error, files can be missing in the list: "));
    // Like the lists, hashdeep writes its messages in UTF-8 on all systems
    error->addLast(collectionText(newData));
}

void MainWindow::hashDeepFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    hashDeepUpdateList();
    hashdeep_partFile.close();
    hashRun->reject();

    QString problem;
    if (hashdeep_writeError == true) {
        problem = tr("Error writing the list: ") + hashdeep_partFile.errorString();
    } else if (hashdeep_killed == true) {
        problem = tr("HashDeep was stopped.");
    } else if (exitStatus == QProcess::CrashExit) {
        problem = tr("HashDeep crashed.");
    } else if (exitCode != 0) {
        problem = tr("HashDeep terminated unexpectedly.");
    } else {
        problem = finishHashList();
    }

    if (problem.isEmpty() == true) {
        updateTable(hashdeep_resultFile);
        if (hashdeep_trashFiles > 0) {
            error->newErr(tr("%1 files are in the trash. They were left out of the list, because they do not count as copies.").arg(hashdeep_trashFiles));
        }
    } else {
        error->newErr(problem);
        error->addLast(tr(" The list must not be used, it is saved as: ") + hashdeep_partFile.fileName());
    }
    error->checkForErrors();
}

void MainWindow::hashDeepUpdateList()
{
    QByteArray newData = hashdeep_bin.readAllStandardOutput();
    if ((hashdeep_writeError == true) or (newData.isEmpty() == true)) {
        return;
    }
    if ((hashdeep_partFile.write(newData) != newData.size()) or (hashdeep_partFile.flush() == false)) {
        hashdeep_writeError = true;
        hashdeep_bin.kill();
    }
}

// Checks the list and saves it with its name, returns an empty text if all went well
QString MainWindow::finishHashList()
{
    QString partName = QFileInfo(hashdeep_partFile).fileName();
    QString resultName = QFileInfo(hashdeep_resultFile).fileName();

    CollectionReader list;
    CollectionWriter output;
    list.open(hashdeep_partFile.fileName());
    output.open(hashdeep_resultFile, list);
    // A deleted file in the trash is no copy. Only if the trash itself was chosen, its files are wanted.
    bool leaveOutTrash = (isInTrash(hashdeep_folder.toUtf8() + "/") == false);
    while (list.readLine() == true) {
        if ((leaveOutTrash == true) and (list.isComment() == false) and (isInTrash(list.path()) == true)) {
            hashdeep_trashFiles++;
            continue;
        }
        // In the hashed folder the list would contain itself, with the hash of an unfinished file
        QString path = collectionText(list.path());
        bool isListItself = false;
        if ((list.isComment() == false) and (path.endsWith(partName) || path.endsWith(resultName))) {
            isListItself = isSameFile(path, hashdeep_partFile.fileName()) || isSameFile(path, hashdeep_resultFile);
        }
        if (isListItself == false) {
            output.writeLine(list.line());
        }
    }
    if (output.finish(list) == false) {
        return output.errorText();
    }
    hashdeep_partFile.remove();
    return "";
}

void MainWindow::hashDeepError(QProcess::ProcessError err)
{
    if(err == QProcess::FailedToStart) {
        hashdeep_partFile.close();
        hashdeep_partFile.remove();
        hashRun->reject();
        error->report(tr("HashDeep could not be started: ") + hashdeep_bin.program() + " (" + hashdeep_bin.errorString() + ")");
    }
}

void MainWindow::updateTable(QString fileSt)
{
    readFileToMem(fileSt);
    table_model.setup(table_cols, table_headers, &table_content);
    ui->tableView->setModel(&table_model);
    ui->tableView->resizeColumnsToContents();
}

void MainWindow::updateTable()
{
    readFileToMem();
    table_model.setup(table_cols, table_headers, &table_content);
    ui->tableView->setModel(&table_model);
    ui->tableView->resizeColumnsToContents();
}

void MainWindow::readFileToMem() {
    readFileToMem(hashdeep_saveFile);
}


void MainWindow::readFileToMem(QString fileSt)
{
    if (table_used == true){
        MainWindow *newWin = new MainWindow();
        newWin->setFile(fileSt);
        newWin->updateTable();
        newWin->show();
        return;
    }
    hashdeep_saveFile = fileSt;
    table_cols = 0;
    QString topText;
    QString title;
    CollectionReader input;
    if (input.open(hashdeep_saveFile) == true) {
        topText.append(collectionText(input.titleLine()) + "\n");
        topText.append(collectionText(input.columnLine()) + "\n");
        table_headers = collectionText(input.columnLine().mid(5)).split(",");
        table_cols = table_headers.size();
        table_headers.removeLast();
        table_headers.prepend("filename");
        while (input.readLine() == true) {
            if (input.isComment() == true) {
                topText.append(collectionText(input.line()) + "\n");
            } else {
                table_content << collectionText(input.line());
            }
        }
    }
    if (input.errorText().isEmpty() == false) {
        // A damaged list is not shown, it would look complete
        error->newErr(input.errorText());
        table_content.clear();
        table_headers.clear();
        table_cols = 0;
    } else {
        table_used = true;
        ui->plainTextEdit->appendPlainText(topText);
    }

    title = fileSt;
    title.append(" - ");
    title.append(QString("%1").arg(table_content.count()));
    title.append(tr(" files"));
    setWindowTitle(title);

    error->checkForErrors();
}

void MainWindow::setFile(QString file_String)
{
    hashdeep_saveFile = file_String;
}


void MainWindow::on_actionOpen_triggered()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    QString openFile = settings.value("dataPlace").toString();

    openFile = QFileDialog::getOpenFileName(this, tr("Select a File"), openFile, tr("Text Files (*.txt);;All Files (*.*)"));
    if (openFile.isEmpty() == false) {
        settings.setValue("dataPlace", openFile);
        updateTable(openFile);
    }
}

void MainWindow::on_actionCalculate_Hashes_triggered()
{
    hashIt = new DialogCalcHash(this);
    hashIt->setErrDB(error);
    hashIt->show();
}

void MainWindow::on_actionSync_Directories_triggered()
{
    DialogRsync *rsync = new DialogRsync();
    rsync->setErrDB(error);
    rsync->show();
}

void MainWindow::on_actionModify_Path_triggered()
{
    modifyPath = new DialogModifyPath(this);
    modifyPath->setErrDB(error);
    modifyPath->setLoadFile(hashdeep_saveFile);
    modifyPath->show();
}

void MainWindow::on_actionRemove_Path_triggered()
{
    removePath = new DialogRemovePath(this);
    removePath->setErrDB(error);
    removePath->setLoadFile(hashdeep_saveFile);
    removePath->show();
}

void MainWindow::on_actionExtract_Path_triggered()
{
    extractPath = new DialogExtractPath(this);
    extractPath->setErrDB(error);
    extractPath->setLoadFile(hashdeep_saveFile);
    extractPath->show();
}

void MainWindow::on_actionRemove_Files_triggered()
{
    removeFiles = new DialogRemoveFiles(this);
    removeFiles->setErrDB(error);
    removeFiles->setLoadFile(hashdeep_saveFile);
    removeFiles->show();
}

void MainWindow::on_actionAdd_Files_triggered()
{
    addFiles = new DialogAddFiles(this);
    addFiles->setErrDB(error);
    addFiles->setLoadFile(hashdeep_saveFile);
    addFiles->show();
}

void MainWindow::on_actionJoin_Files_triggered()
{
    joinFiles = new DialogJoinFiles(this);
    joinFiles->setErrDB(error);
    joinFiles->setLoadFile(hashdeep_saveFile);
    joinFiles->show();
}

void MainWindow::on_actionPositive_Hashing_triggered()
{
    positiveHashing = new DialogPositiveHashing(this);
    positiveHashing->setErrDB(error);
    positiveHashing->setLoadFile(hashdeep_saveFile);
    positiveHashing->show();
}

void MainWindow::on_actionNegative_Hashing_triggered()
{
    negativeHashing = new DialogNegativeHashing(this);
    negativeHashing->setErrDB(error);
    negativeHashing->setLoadFile(hashdeep_saveFile);
    negativeHashing->show();
}


void MainWindow::on_actionFind_Duplicates_triggered()
{
    findDuplicates = new DialogFindDuplicates(this);
    findDuplicates->setErrDB(error);
    findDuplicates->setLoadFile(hashdeep_saveFile);
    findDuplicates->show();
}

void MainWindow::on_actionFind_Duplicate_Directories_triggered()
{
    duplicateDirs = new DialogDuplicateDirs(this);
    duplicateDirs->setErrDB(error);
    duplicateDirs->setLoadFile(hashdeep_saveFile);
    duplicateDirs->show();
}


void MainWindow::on_actionFind_Long_Names_triggered()
{
    findLongName = new DialogFindLongName(this);
    findLongName->setErrDB(error);
    findLongName->setLoadFile(hashdeep_saveFile);
    findLongName->show();
}


void MainWindow::on_actionCompare_Files_triggered()
{
    diffTool = new DialogDiffTool(this);
    diffTool->setErrDB(error);
    diffTool->setLoadFile(hashdeep_saveFile);
    diffTool->show();
}

void MainWindow::on_actionDelete_Files_from_List_triggered()
{
    deleteFiles = new DialogDeleteFiles(this);
    deleteFiles->setErrDB(error);
    deleteFiles->setLoadFile(hashdeep_saveFile);
    deleteFiles->show();
}

void MainWindow::on_actionDelete_Empty_Directories_triggered()
{
    delEmptyDir = new DialogDelEmptyDir(this);
    delEmptyDir->setErrDB(error);
    delEmptyDir->show();
}

void MainWindow::on_actionSupport_triggered()
{
    QUrl urlLink("https://github.com/untergasser/filecalibur/");
    QDesktopServices::openUrl(urlLink);
}

void MainWindow::on_actionHashdeep_triggered()
{
    QUrl urlLink("https://github.com/jessek/hashdeep/");
    QDesktopServices::openUrl(urlLink);
}

void MainWindow::on_actionWinmerge_triggered()
{
    QUrl urlLink("http://winmerge.org/");
    QDesktopServices::openUrl(urlLink);
}

void MainWindow::on_actionFilecalibur_on_GitHub_triggered()
{
    QUrl urlLink("https://github.com/untergasser/filecalibur/");
    QDesktopServices::openUrl(urlLink);
}

void MainWindow::on_actionTutorials_triggered()
{
    if (QLocale::system().name().startsWith("de") == true) {
        QUrl urlLink("http://www.filecalibur.de/");
        QDesktopServices::openUrl(urlLink);
    } else {
        QUrl urlLink("http://www.filecalibur.com");
        QDesktopServices::openUrl(urlLink);
    }
}

void MainWindow::on_actionManual_triggered()
{
    DialogManual *manual = new DialogManual(this);
    QString text = "";
    if (QLocale::system().name().startsWith("de") == true) {
        QFile file(":/manual_de.htm");
        file.open(QIODevice::ReadOnly);
        text = QString::fromUtf8(file.readAll());
        file.close();
    } else {
        QFile file(":/manual_en.htm");
        file.open(QIODevice::ReadOnly);
        text = QString::fromUtf8(file.readAll());
        file.close();
    }
    manual->setManual(text);
    manual->show();
}

void MainWindow::on_actionAbout_triggered()
{
    DialogAbout *about = new DialogAbout(programVersion, this);
    QFile file(":/license.txt");
    file.open(QIODevice::ReadOnly);
    QString text = QString::fromUtf8(file.readAll());
    file.close();
    about->setLicense(text);
    about->show();
}

void MainWindow::on_actionClose_triggered()
{
    this->close();
}

void MainWindow::on_actionExit_triggered()
{
    this->close();
}

void MainWindow::on_tableView_doubleClicked(const QModelIndex &index)
{
    if (index.column() != 0) {
        return;
    }
    QString filePath = table_model.data(index, Qt::DisplayRole).toString();
    QFileInfo checkFile(filePath);
    if (checkFile.exists() && checkFile.isFile()) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(checkFile.canonicalFilePath()));
    }
}
