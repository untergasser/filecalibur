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

#include "dialogrunrsync.h"
#include "ui_dialogrunrsync.h"

#include <QDir>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

// Robocopy writes in the code page of the console, it differs from the one of other programs on Windows
static QString programText(QByteArray bytes)
{
#ifdef Q_OS_WIN
    int size = int(bytes.size());
    int length = MultiByteToWideChar(CP_OEMCP, 0, bytes.constData(), size, nullptr, 0);
    QString text(length, QChar(' '));
    MultiByteToWideChar(CP_OEMCP, 0, bytes.constData(), size, reinterpret_cast<wchar_t *>(text.data()), length);
    return text;
#else
    return QString::fromLocal8Bit(bytes);
#endif
}

// The argument as it has to be written in a script
static QString quoted(QString argument)
{
#ifdef Q_OS_WIN
    QString harmless = "-_./:\\";
#else
    QString harmless = "-_./:";
#endif
    bool needsQuotes = false;
    for (const QChar &letter : argument) {
        if ((letter.isLetterOrNumber() == false) and (harmless.contains(letter) == false)) {
            needsQuotes = true;
        }
    }
    if (needsQuotes == false) {
        return argument;
    }
#ifdef Q_OS_WIN
    // Only a drive like D:\ ends with a backslash, and it needs no quotes. Before
    // or behind the closing quote the backslash would change the command.
    return "\"" + argument + "\"";
#else
    return "'" + argument.replace("'", "'\\''") + "'";
#endif
}

DialogRunRsync::DialogRunRsync(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogRunRsync)
{
    ui->setupUi(this);
#ifndef Q_OS_WIN
    ui->labelBatchInfo->hide();
#endif
    rsync_running = false;
    rsync_killed = false;
    connect(&rsync_bin, SIGNAL(readyReadStandardOutput()), this, SLOT(rsyncUpdateText()));
    connect(&rsync_bin, SIGNAL(readyReadStandardError()), this, SLOT(rsyncUpdateError()));
    connect(&rsync_bin, SIGNAL(finished(int,QProcess::ExitStatus)), this, SLOT(rsyncFinished(int,QProcess::ExitStatus)));
    connect(&rsync_bin, SIGNAL(errorOccurred(QProcess::ProcessError)), this, SLOT(rsyncError(QProcess::ProcessError)));
    connect(ui->pushButton, SIGNAL(released()), this, SLOT(killRsync()));
}

DialogRunRsync::~DialogRunRsync()
{
    delete ui;
}

void DialogRunRsync::setCommand(QStringList com)
{
    command = com;
}

void DialogRunRsync::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogRunRsync::runRsync()
{
#ifdef Q_OS_WIN
    rsync_binPath = "robocopy";
#else
    rsync_binPath = "rsync";
#endif

    QStringList words;
    words << rsync_binPath;
    for (const QString &argument : command) {
        words << quoted(argument);
    }
    ui->lineEditCommand->setText(words.join(" "));
    ui->lineEditCommand->setCursorPosition(0);

    rsync_running = true;
    rsync_bin.start(rsync_binPath, command);
    rsync_bin.closeWriteChannel();
}

void DialogRunRsync::reject()
{
    // Only the button ends a running sync, not closing the window
    if (rsync_running == false) {
        QDialog::reject();
    }
}

void DialogRunRsync::killRsync()
{
    if (rsync_running == true){
        rsync_killed = true;
        rsync_bin.kill();
    }
}

void DialogRunRsync::rsyncUpdateError()
{
    QByteArray newData = rsync_bin.readAllStandardError();
    ErrorMessage.append(programText(newData));
}

void DialogRunRsync::rsyncUpdateText()
{
    QByteArray newData = rsync_bin.readAllStandardOutput();
    ui->plainTextEdit->appendPlainText(programText(newData));

    // Rsync only mentions skipped links here, a line can arrive in two parts
    QByteArray skipped = "skipping non-regular file ";
    rsync_data.append(newData);
    QByteArrayList lines = rsync_data.split('\n');
    rsync_data = lines.takeLast();
    for (const QByteArray &line : lines) {
        if (line.startsWith(skipped) == true) {
            skippedLinks << programText(line.mid(skipped.size()));
        }
    }
}

void DialogRunRsync::rsyncFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
#ifdef Q_OS_WIN
    // Robocopy reports success with the codes below 8
    bool failed = (exitCode >= 8);
#else
    bool failed = (exitCode != 0);
#endif

    QString title = tr("Sync Finished");
    if (rsync_killed == true) {
        // Stopped by the user, what the program says about it is no help
        title = tr("Sync Stopped");
        ErrorMessage = tr("Sync: Stopped, the target may be incomplete. Start the sync again to complete it.");
        skippedLinks.clear();
    } else if (exitStatus == QProcess::CrashExit) {
        title = tr("Sync Failed");
        ErrorMessage.append(tr("%1 crashed.").arg(rsync_binPath));
    } else if (failed == true) {
        title = tr("Sync Failed");
        ErrorMessage.append(tr("%1 ended with error code %2, the target may be incomplete.").arg(rsync_binPath).arg(exitCode));
    }
    setWindowTitle(title);
    unhideTarget();
    rsync_running = false;
    ui->pushButton->setText(tr("Close"));
    showErrors();
}

void DialogRunRsync::rsyncError(QProcess::ProcessError err)
{
    if(err == QProcess::FailedToStart) {
        setWindowTitle(tr("Sync Failed"));
        ErrorMessage.append(tr("%1 could not be started.").arg(rsync_binPath));
        rsync_running = false;
        ui->pushButton->setText(tr("Close"));
        showErrors();
    }
}

// The root of a drive is hidden, and robocopy also hides the target if it copies a whole drive.
// Then a backup looks as if it was gone.
void DialogRunRsync::unhideTarget()
{
#ifdef Q_OS_WIN
    // The command of robocopy starts with source and target
    QString target = command.at(1);
    if ((QDir(command.at(0)).isRoot() == false) or (QDir(target).isRoot() == true)) {
        return;
    }
    const wchar_t *path = reinterpret_cast<const wchar_t *>(target.utf16());
    const DWORD hiding = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM;
    DWORD attributes = GetFileAttributesW(path);
    if ((attributes == INVALID_FILE_ATTRIBUTES) or ((attributes & hiding) == 0)) {
        return;
    }
    if (SetFileAttributesW(path, attributes & ~hiding) == 0) {
        error->newErr(tr("Sync: The target directory is hidden now and could not be made visible again: ") + target);
    }
#endif
}

void DialogRunRsync::showErrors()
{
    if (ErrorMessage.isEmpty() == false) {
        error->newErr(ErrorMessage);
        ErrorMessage.clear();
    }
    if (skippedLinks.isEmpty() == false) {
        QString names = skippedLinks.mid(0, 10).join("\n");
        if (skippedLinks.size() > 10) {
            names.append("\n...");
        }
        int skipped = static_cast<int>(skippedLinks.size());
        error->newErr(tr("Sync: %n links or special files of the source were not copied:\n%1", nullptr, skipped)
                      .arg(names));
        skippedLinks.clear();
    }
    error->checkForErrors();
}
