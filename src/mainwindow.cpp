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
#include "hashtypes.h"

#include <QApplication>

#ifndef Q_OS_WIN
#include <sys/stat.h>
#endif

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    programVersion = "Version 1.0.0";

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

void MainWindow::runHashes(QString program, QStringList hashes, QStringList arguments, QString saFi)
{
    if (hashdeep_bin.state() != QProcess::NotRunning) {
        error->report(tr("%1 is still running in this window, the new run was not started.").arg(HashProgram::label(hashdeep_program)));
        return;
    }

    // hashdeep_saveFile stays the file shown in this window
    hashdeep_resultFile = saFi;
    hashdeep_program = program;
    hashdeep_folder = arguments.last();
    hashdeep_trashFiles = 0;
    hashdeep_killed = false;
    hashdeep_writeError = false;
    hashdeep_hasMessage = false;

    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    if (program == "rhash") {
        // RHash uses only the first settings file it finds. With this empty one no other settings can
        // leave out files or change the lines.
        rhash_settings.reset(new QTemporaryDir());
        QFile settingsFile(rhash_settings->filePath("rhash/rhashrc"));
        if ((rhash_settings->isValid() == false) or (QDir(rhash_settings->path()).mkdir("rhash") == false)
                or (settingsFile.open(QIODevice::WriteOnly) == false)) {
            error->report(tr("Error opening file for writing: ") + QDir::tempPath());
            return;
        }
        environment.insert("XDG_CONFIG_HOME", rhash_settings->path());
        // For Windows
        environment.insert("APPDATA", QDir::toNativeSeparators(rhash_settings->path()));
    }
    hashdeep_bin.setProcessEnvironment(environment);

    // An incomplete list looks like a complete one, so it gets its name only at the end.
    // Hashdeep and RHash do not notice a full disk, therefore the list is written here.
    hashdeep_partFile.setFileName(hashdeep_resultFile + ".part");
    if (hashdeep_partFile.open(QIODevice::WriteOnly) == false) {
        error->report(tr("Error opening file for writing: ") + hashdeep_partFile.fileName() + " (" + hashdeep_partFile.errorString() + ")");
        return;
    }

    if (program == "rhash") {
        // RHash writes the same lines as hashdeep, but not the beginning of the list
        QByteArray beginning = "%%%% HASHDEEP-1.0\n%%%% size," + hashes.join(",").toLatin1() + ",filename\n";
        beginning.append("## Invoked from: " + QDir::currentPath().toUtf8() + "\n");
        beginning.append("## $ rhash " + arguments.join(" ").toUtf8() + "\n## \n");
        hashdeep_writeError = (hashdeep_partFile.write(beginning) != beginning.size());
    }

    // Needed before the start, which can already report an error
    hashRun = new DialogRunHashDeep(HashProgram::label(program), this);
    hashRun->show();

    hashdeep_bin.start(HashProgram::path(program), arguments);
    hashdeep_bin.closeWriteChannel();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (hashdeep_bin.state() != QProcess::NotRunning) {
        error->report(tr("%1 is still running in this window. Wait until it is finished or stop it.").arg(HashProgram::label(hashdeep_program)));
        event->ignore();
        return;
    }
    // Its dialogs would end with it, one with unsaved decisions asks before
    const QList<QDialog *> dialogs = findChildren<QDialog *>(Qt::FindDirectChildrenOnly);
    for (QDialog *dialog : dialogs) {
        if ((dialog->isVisible() == true) and (dialog->close() == false)) {
            event->ignore();
            return;
        }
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
    hashdeep_hasMessage = true;
    error->newErr(tr("%1 reported an error, files can be missing in the list: ").arg(HashProgram::label(hashdeep_program)));
    // Like the lists, the messages are in UTF-8 on all systems
    error->addLast(collectionText(newData));
}

void MainWindow::hashDeepFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    hashDeepUpdateList();
    hashdeep_partFile.close();
    rhash_settings.reset();
    hashRun->reject();

    // RHash ends with 1 if it could not read single files, hashdeep still ends with 0 then
    bool onlySomeFailed = (hashdeep_program == "rhash") and (exitCode == 1);
    QString problem;
    if (hashdeep_writeError == true) {
        problem = tr("Error writing the list: ") + hashdeep_partFile.errorString();
    } else if (hashdeep_killed == true) {
        problem = tr("%1 was stopped.").arg(HashProgram::label(hashdeep_program));
    } else if (exitStatus == QProcess::CrashExit) {
        problem = tr("%1 crashed.").arg(HashProgram::label(hashdeep_program));
    } else if ((exitCode != 0) and (onlySomeFailed == false)) {
        problem = tr("%1 terminated unexpectedly.").arg(HashProgram::label(hashdeep_program));
    } else {
        if ((exitCode != 0) and (hashdeep_hasMessage == false)) {
            error->newErr(tr("%1 reported an error, files can be missing in the list: ").arg(HashProgram::label(hashdeep_program)));
        }
        problem = finishHashList();
    }

    if (problem.isEmpty() == true) {
        updateTable(hashdeep_resultFile);
        if (hashdeep_trashFiles > 0) {
            error->newErr(tr("%n files are in the trash. They were left out of the list because they do not count as duplicates.",
                             nullptr, hashdeep_trashFiles));
        }
    } else {
        error->newErr(problem);
        error->addLast("\n" + tr("The list must not be used, it is saved as: ") + hashdeep_partFile.fileName());
    }
    error->checkForErrors();
}

void MainWindow::hashDeepUpdateList()
{
    QByteArray newData = hashdeep_bin.readAllStandardOutput();
    if ((hashdeep_writeError == true) or (newData.isEmpty() == true)) {
        return;
    }
#ifdef Q_OS_WIN
    if (hashdeep_program == "rhash") {
        // The beginning of the list is written without it, and no file name on Windows contains it
        newData.replace('\r', "");
    }
#endif
    if ((hashdeep_partFile.write(newData) != newData.size()) or (hashdeep_partFile.flush() == false)) {
        hashdeep_writeError = true;
        hashdeep_bin.kill();
    }
}

// RHash also calculates the hashes of links. The same file would be listed twice and look like a
// duplicate that can be deleted.
static bool isLink(QByteArray path)
{
#ifdef Q_OS_WIN
    return QFileInfo(collectionText(path)).isSymbolicLink();
#else
    // With the bytes of the path, so that unusual names work as well
    struct stat info;
    return (lstat(path.constData(), &info) == 0) and (S_ISLNK(info.st_mode));
#endif
}

// A name with a line break is split into two lines. The second one can look like the entry of a file
// outside of the hashed folder or like a comment, but comments only come before the first entry.
// No name on Windows contains a line break.
static bool isFromLineBreak(const CollectionReader &list, QByteArray folder, bool hasEntries)
{
#ifdef Q_OS_WIN
    Q_UNUSED(list);
    Q_UNUSED(folder);
    Q_UNUSED(hasEntries);
    return false;
#else
    if (list.isComment() == true) {
        return hasEntries;
    }
    return isBelowPath(list.path(), folder) == false;
#endif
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
    bool isEmpty = true;
    bool hasEntries = false;
    // Hashdeep and RHash write the paths like this
    QByteArray fullFolder = QFile::encodeName(QDir::cleanPath(QDir::current().absoluteFilePath(hashdeep_folder)));
    while (list.readLine() == true) {
        if (isFromLineBreak(list, fullFolder, hasEntries) == true) {
            return tr("Line %1 comes from a file or directory name with a line break. Rename it and calculate the hashes again: %2")
                   .arg(QString::number(list.currentLineNumber()), collectionText(list.line()));
        }
        if (list.isComment() == false) {
            hasEntries = true;
        }
        if ((leaveOutTrash == true) and (list.isComment() == false) and (isInTrash(list.path()) == true)) {
            hashdeep_trashFiles++;
            continue;
        }
        if ((hashdeep_program == "rhash") and (list.isComment() == false) and (isLink(list.path()) == true)) {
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
            if (list.isComment() == false) {
                isEmpty = false;
            }
        }
    }
    if (output.finish(list) == false) {
        return output.errorText();
    }
    if (isEmpty == true) {
        error->newErr(tr("The list is empty, no files were found in: ") + hashdeep_folder);
    }
    hashdeep_partFile.remove();
    return "";
}

void MainWindow::hashDeepError(QProcess::ProcessError err)
{
    if(err == QProcess::FailedToStart) {
        hashdeep_partFile.close();
        hashdeep_partFile.remove();
        rhash_settings.reset();
        hashRun->reject();
        error->report(tr("%1 could not be started: ").arg(HashProgram::label(hashdeep_program)) + hashdeep_bin.program() + " (" + hashdeep_bin.errorString() + ")");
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
        table_headers.append("filename");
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
    title.append(tr("%n files", nullptr, static_cast<int>(table_content.count())));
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

void MainWindow::on_actionComplete_Hashing_triggered()
{
    completeHashing = new DialogCompleteHashing(this);
    completeHashing->setErrDB(error);
    completeHashing->setLoadFile(hashdeep_saveFile);
    completeHashing->show();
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

void MainWindow::on_actionFind_Files_triggered()
{
    findFiles = new DialogFindFiles(this);
    findFiles->setErrDB(error);
    findFiles->setLoadFile(hashdeep_saveFile);
    findFiles->show();
}

void MainWindow::on_actionDuplicates_by_Number_triggered()
{
    duplicatesByNumber = new DialogDuplicatesByNumber(this);
    duplicatesByNumber->setErrDB(error);
    duplicatesByNumber->setLoadFile(hashdeep_saveFile);
    duplicatesByNumber->show();
}

void MainWindow::on_actionFile_Manager_triggered()
{
    fileManagerStart = new DialogFileManagerStart(this);
    fileManagerStart->setErrDB(error);
    fileManagerStart->setLoadFile(hashdeep_saveFile);
    fileManagerStart->show();
}


void MainWindow::on_actionCompare_Files_triggered()
{
    diffTool = new DialogDiffTool(this);
    diffTool->setErrDB(error);
    diffTool->setLoadFile(hashdeep_saveFile);
    diffTool->show();
}

void MainWindow::on_actionCopy_Files_from_List_triggered()
{
    copyFiles = new DialogCopyFiles(this);
    copyFiles->setErrDB(error);
    copyFiles->setLoadFile(hashdeep_saveFile);
    copyFiles->show();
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

void MainWindow::on_actionRhash_triggered()
{
    QUrl urlLink("https://github.com/rhash/RHash/");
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
        if (file.open(QIODevice::ReadOnly) == true) {
            text = QString::fromUtf8(file.readAll());
            file.close();
        }
    } else {
        QFile file(":/manual_en.htm");
        if (file.open(QIODevice::ReadOnly) == true) {
            text = QString::fromUtf8(file.readAll());
            file.close();
        }
    }
    manual->setManual(text);
    manual->show();
}

void MainWindow::on_actionAbout_triggered()
{
    DialogAbout *about = new DialogAbout(programVersion, this);
    QFile file(":/license.txt");
    QString text = "";
    if (file.open(QIODevice::ReadOnly) == true) {
        text = QString::fromUtf8(file.readAll());
        file.close();
    }
    about->setLicense(text);
    about->show();
}

void MainWindow::on_actionClose_triggered()
{
    this->close();
}

void MainWindow::on_actionExit_triggered()
{
    // A window that waits for a running step would be closed in the middle of it
    if (QApplication::activeModalWidget() != nullptr) {
        error->report(tr("A window is still busy. Wait until it is finished."));
        return;
    }
    // Close only closes this window. A window with a running program stays open.
    qApp->closeAllWindows();
}

void MainWindow::on_tableView_doubleClicked(const QModelIndex &index)
{
    if (index.column() != table_cols - 1) {
        return;
    }
    QString filePath = table_model.data(index, Qt::DisplayRole).toString();
    QFileInfo checkFile(filePath);
    if (checkFile.exists() && checkFile.isFile()) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(checkFile.canonicalFilePath()));
    }
}
