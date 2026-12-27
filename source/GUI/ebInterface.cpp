/*
################################################################################
#
#  egs_brachy_GUI ebInterface.cpp
#  Copyright (C) 2021 Shannon Jarvis, Martin Martinov, and Rowan Thomson
#
#  This file is part of egs_brachy_GUI
#
#  egs_brachy_GUI is free software: you can redistribute it and/or modify it
#  under the terms of the GNU Affero General Public License as published
#  by the Free Software Foundation, either version 3 of the License, or
#  (at your option) any later version.
#
#  egs_brachy_GUI is distributed in the hope that it will be useful, but
#  WITHOUT ANY WARRANTY; without even the implied warranty of
#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
#  Affero General Public License for more details:
#  <http://www.gnu.org/licenses/>.
#
################################################################################
#
#  When egs_brachy is used for publications, please cite our paper:
#  M. J. P. Chamberland, R. E. P. Taylor, D. W. O. Rogers, and R. M. Thomson,
#  egs brachy: a versatile and fast Monte Carlo code for brachytherapy,
#  Phys. Med. Biol. 61, 8214-8231 (2016).
#
#  When egs_brachy_GUI is used for publications, please cite our paper:
#  To Be Announced
#
################################################################################
#
#  Author:        Shannon Jarvis
#                 Martin Martinov (martinov@physics.carleton.ca)
#
#  Contributors:  Rowan Thomson (rthomson@physics.carleton.ca)
#
################################################################################
*/
#include "ebInterface.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMessageBox>
#include <QProcess>
#include <QSaveFile>
#include <QTextStream>

// Constructors
ebInterface::ebInterface()
	: allowedNums(QRegExp(REGEX_REAL_POS)) {
	parent = (Interface*)parentWidget();
	
	console = new consoleWindow;
	ebProcess = new QProcess; // runs egs_brachy
	evProcess = new QProcess; // runs egs_view
	ebProcess->setProcessChannelMode(QProcess::MergedChannels); // Merge output and errors
	
	createLayout();                      
	connectLayout();
}

ebInterface::ebInterface(Interface* p)
	: allowedNums(QRegExp(REGEX_REAL_POS)) {
	parent = p;
	
	console = new consoleWindow();
	ebProcess = new QProcess; // runs egs_brachy
	evProcess = new QProcess; // runs egs_view
	ebProcess->setProcessChannelMode(QProcess::MergedChannels); // Merge output and errors
	
	createLayout();
	connectLayout();
}

// Destructor
ebInterface::~ebInterface() {
	if (ebProcess) {
		ebProcess->blockSignals(true);
		if (ebProcess->state() != QProcess::NotRunning) {
			ebProcess->kill();
			ebProcess->waitForFinished(3000);
		}
		delete ebProcess;
	}
	if (evProcess) {
		evProcess->blockSignals(true);
		if (evProcess->state() != QProcess::NotRunning) {
			evProcess->kill();
			evProcess->waitForFinished(3000);
		}
		delete evProcess;
	}
	delete console;
}

// Layout Settings
void ebInterface::createLayout() {
	mainLayout = new QGridLayout();
	QString ttt = ""; // tool tip text
	
	// Define simulation options widget
	
	// Top level
	simulationOptions = new QFrame;
	simulationLayout  = new QGridLayout;
	simulationLabel   = new QLabel(tr("<b>Simulation Options</b>"));
	
	// The name for the simulation
	fileNameLabel     = new QLabel(tr("Simulation name"));
	fileNameLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	fileNameEdit      = new QLineEdit(QString("ebGUI_")+QLocale::c().toString(QDateTime::currentDateTime(), "yyMMMdd_hhmm"));
	
	ttt = tr("Input/output (egsinp/3ddose) file name");
	fileNameLabel->setToolTip(ttt);
	fileNameEdit->setToolTip(ttt);
	
	// Number of histories
	ncaseLabel        = new QLabel(tr("Histories"));
	ncaseLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	ncaseEdit         = new QLineEdit(parent->data->def_ncase);
	
	ttt = tr("Number of histories (ncase) for simulation; "
			 "simulation time is linearly proportional to ncase and "
			 "dose uncertainty is inversely proportional to the square root of ncase.");
	ncaseLabel->setToolTip(ttt);
	ncaseEdit->setToolTip(ttt);
	
	// Volume correction
	volCorBox         = new QCheckBox(tr("Volume correction"));
	if (parent->data->def_volCor.compare("correct")==0)
		volCorBox->setChecked(true);
	volCorLabel       = new QLabel(tr("Point density"));
	volCorLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	volCorDen         = new QLineEdit(parent->data->def_volDen);
	
	ttt = tr("Corrects dose to voxels containing sources, by removing the fraction "
			 "of the volume occupied by the source.");
	volCorBox->setToolTip(ttt);
	
	ttt = tr("Number of points used to find the source volume fraction.");
	volCorLabel->setToolTip(ttt);
	volCorDen->setToolTip(ttt);
	
	// Data files used for the simulation	
	transportLabel    = new QLabel(tr("Transport options"));
	transportLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	transportEdit     = new QLineEdit(parent->data->transport_location);
	transportEdit->setEnabled(false);
	transportEdit->setToolTip(parent->data->transport_location);
	transportLoad     = new QPushButton(tr("Load"));
	
	ttt = tr("Generic EGSnrc transport templates, change with care.");
	transportLoad->setToolTip(ttt);
	transportLabel->setToolTip(ttt);
	
	materialLabel     = new QLabel(tr("Material data"));
	materialLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	materialEdit      = new QLineEdit(parent->data->material_location);
	materialEdit->setEnabled(false);
	materialEdit->setToolTip(parent->data->material_location);
	materialLoad      = new QPushButton(tr("Load"));
	
	ttt = tr("Generic EGSnrc transport templates, change with care.");
	materialLoad->setToolTip(ttt);
	materialLabel->setToolTip(ttt);
	
	muenLabel         = new QLabel(tr("Muen data"));
	muenLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	muenEdit          = new QLineEdit(parent->data->muen_location);
	muenEdit->setEnabled(false);
	muenEdit->setToolTip(parent->data->muen_location);
	muenLoad          = new QPushButton(tr("Load"));
	
	ttt = tr("Generic EGSnrc transport templates, change with care.");
	muenLoad->setToolTip(ttt);
	muenLabel->setToolTip(ttt);
	
	// Simulation parameters
	edepBox = new QCheckBox(tr("Score edep"));
	
	ttt = tr("Output additional 3ddose file where track length scoring "
	         "is not used for scoring, instead using the classical "
			 "interaction scoring scheme.");
	edepBox->setToolTip(ttt);
	
	waterBox = new QCheckBox(tr("TG-43"));
	
	ttt = tr("Replace phantom geometry with pure nominal density water "
	         "and use superposition mode for seeds to create a TG-43 "
			 "equivalent simulation.");
	waterBox->setToolTip(ttt);
	
	runModeLabel      = new QLabel(tr("Run mode"));
	runModeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	runModeBox        = new QComboBox;
	runModeBox->addItem("normal");
	runModeBox->addItem("superposition");
	
	ttt = tr("Run a normal simulation where sources are present at all locations "
			 "or a superposition simulation where only the source in which a particle "
			 "is generated is present for that particle's history, useful for TG-43.");
	runModeLabel->setToolTip(ttt);
	runModeBox->setToolTip(ttt);
	
	njobLabel         = new QLabel(tr("Number of cores"));
	njobLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	njobBox           = new QComboBox;
	njobBox->addItem("Interactive");
	njobBox->view()->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
	for (int i = 2; i <= QThread::idealThreadCount(); i++)
		njobBox->addItem(QString::number(i));
	
	ttt = tr("Run a simulation interactively (1 core) where all simulation information is "
			 "output to the console (useful for debugging), or run a simulation on n "
			 "separate cores.");
	njobLabel->setToolTip(ttt);
	njobBox->setToolTip(ttt);
	
	// Run egs_brachy
	runButton = new QPushButton(tr("Run egs_brachy"));
	ttt = tr("Start egs_brachy simulation and create 3ddose files.");
	runButton->setToolTip(ttt);
	
	// Other options
	saveButton = new QPushButton("Save egsinp");
	ttt = tr("Save egsinp file for use outside of eb_gui.");
	saveButton->setToolTip(ttt);
	
	egsViewButton = new QPushButton("Run egs_view");
	ttt = tr("Launch egs_view with current egsinp geometry.  Loading large egsphants may take a while.");
	egsViewButton->setToolTip(ttt);
	
	// Only allow ints
	ncaseEdit->setValidator(&allowedNums);
	volCorDen->setValidator(&allowedNums);
	
	// Setup the widget layout
	simulationLayout->addWidget(simulationLabel,  0, 0, 1, 3);
												  
	simulationLayout->addWidget(fileNameLabel  ,  1, 0, 1, 1);
	simulationLayout->addWidget(fileNameEdit   ,  1, 1, 1, 2);
												  
	simulationLayout->addWidget(ncaseLabel     ,  2, 0, 1, 1);
	simulationLayout->addWidget(ncaseEdit      ,  2, 1, 1, 2);
												  
	simulationLayout->addWidget(volCorBox      ,  3, 0, 1, 1);
	simulationLayout->addWidget(volCorLabel    ,  3, 1, 1, 1);
	simulationLayout->addWidget(volCorDen      ,  3, 2, 1, 1);
												  
	simulationLayout->addWidget(transportLabel ,  4, 0, 1, 1);
	simulationLayout->addWidget(transportLoad  ,  4, 1, 1, 1);
	simulationLayout->addWidget(transportEdit  ,  4, 2, 1, 1);
												  
	simulationLayout->addWidget(materialLabel  ,  5, 0, 1, 1);
	simulationLayout->addWidget(materialLoad   ,  5, 1, 1, 1);
	simulationLayout->addWidget(materialEdit   ,  5, 2, 1, 1);
												  
	simulationLayout->addWidget(muenLabel      ,  6, 0, 1, 1);
	simulationLayout->addWidget(muenLoad       ,  6, 1, 1, 1);
	simulationLayout->addWidget(muenEdit       ,  6, 2, 1, 1);
												  
	simulationLayout->addWidget(runModeLabel   , 10, 0, 1, 1);
	simulationLayout->addWidget(runModeBox     , 10, 1, 1, 1);
	simulationLayout->addWidget(waterBox       , 10, 2, 1, 1);
	
	simulationLayout->addWidget(njobLabel      , 11, 0, 1, 1);
	simulationLayout->addWidget(njobBox        , 11, 1, 1, 1);
	simulationLayout->addWidget(edepBox        , 11, 2, 1, 1);
	
	simulationLayout->addWidget(runButton      , 12, 0, 1, 1);
	simulationLayout->addWidget(saveButton     , 12, 1, 1, 1);
	simulationLayout->addWidget(egsViewButton  , 12, 2, 1, 1);
	
	simulationLayout->setRowStretch(7, 5);
	simulationOptions->setLayout(simulationLayout);
	
	mainLayout->addWidget(simulationOptions,1,2,1,1);
	
	mainLayout->setColumnStretch(0, 5);
	mainLayout->setColumnStretch(1, 5);
	mainLayout->setColumnStretch(2, 5);
	setLayout(mainLayout);
}

void ebInterface::connectLayout() {
	// Volume correction
	connect(volCorBox, SIGNAL(stateChanged(int)),
			this, SLOT(refresh()));
	connect(waterBox, SIGNAL(stateChanged(int)),
			this, SLOT(refresh()));
	
	// Change files
	connect(transportLoad, SIGNAL(released()),
			this, SLOT(loadTransport()));
	connect(materialLoad, SIGNAL(released()),
			this, SLOT(loadMaterial()));
	connect(muenLoad, SIGNAL(released()),
			this, SLOT(loadMuen()));
	
	// Connect console signals
	connect(runButton, SIGNAL(released()),
			this, SLOT(runEB()));
	connect(console->kill, SIGNAL(released()),
			this, SLOT(killEB()));
	connect(console->save, SIGNAL(released()),
			this, SLOT(saveLogEB()));
    connect(ebProcess, SIGNAL(finished(int, QProcess::ExitStatus)), 
        this, SLOT(finishEB(int, QProcess::ExitStatus)));
	connect(ebProcess, SIGNAL(finished(int)),
			this, SLOT(finishEB(int)));
	connect(ebProcess, SIGNAL(readyReadStandardOutput()),
			this, SLOT(writeOutputToConsole()));
	connect(ebProcess, SIGNAL(errorOccurred(QProcess::ProcessError)),
			this, SLOT(handleEBError(QProcess::ProcessError)));
			
	// Other signals
	connect(saveButton, SIGNAL(released()),
			this, SLOT(saveEB()));
	connect(egsViewButton, SIGNAL(released()),
			this, SLOT(runEV()));
}

// Refresh
void ebInterface::refresh() {
	// Parent 
	mainLayout->addWidget(parent->phantomFrame,       0, 0, 1, 1);
	mainLayout->addWidget(parent->sourceFrame,        0, 1, 1, 1);
	parent->sourceRefresh();
	mainLayout->addWidget(parent->transformationFrame,0, 2, 1, 1);
	parent->transformationRefresh();
	mainLayout->addWidget(parent->geometryFrame,      1, 0, 1, 2);
	
	if (volCorBox->isChecked()) {
		volCorDen->setEnabled(true);
		volCorLabel->setEnabled(true);
	}
	else {
		volCorDen->setEnabled(false);
		volCorLabel->setEnabled(false);
	}
	
	if (waterBox->isChecked()) {
		runModeLabel->setEnabled(false);
		runModeBox->setEnabled(false);
	}
	else {
		runModeLabel->setEnabled(true);
		runModeBox->setEnabled(true);
	}
}

// Load files
void ebInterface::loadTransport() {
	QString path = QFileDialog::getOpenFileName(this, tr("Load transportation file"), 
                   parent->data->lib_location+"/transport", tr("Transportation file (*)"));
	
	// Check to see if path is empty
	if (path.length() < 1)
		return;
	
	// Check if it works
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		QMessageBox::warning(0, "file error",
        tr("Could not open selected file."));
        return;
	}
	
	// Check for start and stop blocks
	int blockFlag = 0;
	QString line;
	while (!file.atEnd()) {
		line = file.readLine();
        if (line.contains(":start MC transport parameter:"))
			blockFlag++;
		else if (line.contains(":stop MC transport parameter:"))
			blockFlag++;
    }
	
	if (blockFlag < 2) {
		QMessageBox::warning(0, "file error",
        tr("Did not find a start and stop flag for the MC transport parameter block."));
		return;
	}
	else if (blockFlag > 2) {
		QMessageBox::warning(0, "file error",
        tr("Found too many start and stop flags for the MC transport parameter block."));
		return;
	}
	
	transportEdit->setText(path);
	transportEdit->setToolTip(path);	
}

void ebInterface::loadMaterial() {
	QString path = QFileDialog::getOpenFileName(this, tr("Load material file"),
                   parent->data->lib_location+"/media", tr("Material file (*.dat)"));
	
	// Check to see if path is empty
	if (path.length() < 1)
		return;
	
	// Check if it works
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		QMessageBox::warning(0, "file error",
        tr("Could not open selected file."));
        return;
	}
	
	// Check for start and stop blocks
	int blockFlag = 0;
	while (!file.atEnd()) {
        if (file.readLine().contains("medium =")) {
			blockFlag++;
			break;
		}
    }
	
	if (!blockFlag) {
		QMessageBox::warning(0, "file error",
        tr("Did not find a medium definition in file."));
		return;
	}
	
	materialEdit->setText(path);
	materialEdit->setToolTip(path);	
}

void ebInterface::loadMuen() {
	QString path = QFileDialog::getOpenFileName(this, tr("Load material file"), 
                   parent->data->lib_location+"/muen", tr("Material file (*.muendat)"));
	
	// Check to see if path is empty
	if (path.length() < 1)
		return;
	
	// Check if it works
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		QMessageBox::warning(0, "file error",
        tr("Could not open selected file."));
        return;
	}
	
	// Check for start and stop blocks
	int blockFlag = 0;
	while (!file.atEnd()) {
        if (file.readLine().contains("Muen values for medium MEDIUM =")) {
			blockFlag++;
			break;
		}
    }
	
	if (!blockFlag) {
		QMessageBox::warning(0, "file error",
        tr("Did not find a medium definition in file."));
		return;
	}
	
	muenEdit->setText(path);
	muenEdit->setToolTip(path);
}

// Console functions
void ebInterface::runEB() {
	// Is there currently a selected phantom, source, and transformation file
	if (parent->phantomListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "VPM error",
        tr("No virtual patient model selected."));
		return;
	}
	if (parent->sourceListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "source error",
        tr("No source selected."));
		return;
	}
	if (parent->transformationListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "source location error",
        tr("No source location file selected."));
		return;
	}
	
	// Quit if egs_brachy is running
	if (ebProcess->state() != 0) {// ebProcess is already running something
		QMessageBox::information(0, "egs_brachy error",
        tr("Simulations are already underway, wait for them to finish."));
		return;
	}
	
	// Validate simulation name before modifying files or clearing console
	QString candidateName = fileNameEdit->text().trimmed();
	if (candidateName.endsWith(QStringLiteral(".egsinp"), Qt::CaseInsensitive))
		candidateName.chop(7);
	bool invalidName = candidateName.isEmpty() || candidateName.startsWith('.')
	                   || candidateName.endsWith('.') || candidateName.startsWith('-');
	for (const QChar ch : candidateName) {
		const ushort u = ch.unicode();
		const bool allowed = (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z')
		                     || (u >= '0' && u <= '9') || u == '_' || u == '-' || u == '.';
		if (!allowed) {
			invalidName = true;
			break;
		}
	}
	if (invalidName) {
		QMessageBox::warning(this, tr("egsinp file error"),
		tr("Invalid simulation name. Use letters, digits, '.', '_', or '-' (cannot be empty, start with '.' or '-', end with '.', or contain spaces/path separators)."));
		return;
	}

	// Confirm overwrite before generating input
	const QString egsinp_path = parent->data->eb_location + "/" + candidateName + ".egsinp";
	if (QFileInfo::exists(egsinp_path)) {
		if (QMessageBox::Yes != QMessageBox::question(this, "Name already found",
			tr("An egsinp file named ") + candidateName + tr(" already exists.  Would you like to overwrite it?"))) {
			return;
		}
	}

	if (parent->populateEgsinp()) // Build egsinp before modifying disk
		return; // Quit if error was encountered

	const QString egsinpContent = parent->egsinp->buildInput();
	QSaveFile egsinp(egsinp_path);
	if (!egsinp.open(QIODevice::WriteOnly | QIODevice::Text)) {
		QMessageBox::warning(this, tr("egsinp file error"),
		tr("Failed to create and open file:\n") + egsinp_path + tr("\nError: ") + egsinp.errorString());
		return;
	}
	bool streamOk = true;
	{
		QTextStream output(&egsinp);
		output << egsinpContent;
		output.flush();
		streamOk = (output.status() == QTextStream::Ok);
	}
	if (!streamOk) {
		egsinp.cancelWriting();
		QMessageBox::warning(this, tr("egsinp file error"),
		tr("Failed to write input file:\n") + egsinp_path + tr("\nError: ") + egsinp.errorString());
		return;
	}
	if (!egsinp.commit()) {
		QMessageBox::warning(this, tr("egsinp file error"),
		tr("Failed to commit input file:\n") + egsinp_path + tr("\nError: ") + egsinp.errorString());
		return;
	}

	// Input committed safely; prepare console and launch process
	ebName = candidateName;
	console->outputArea->clear();
	console->show();
	
	ebKillFlag = false; // Reset kill flag, tells user if job failed or was killed
	ebProcess->setWorkingDirectory(parent->data->eb_location); // Go to eb directory
	
    ebProcess->setProcessEnvironment(parent->data->envVars);

    QString eb_exe = "egs_brachy"; // assumes egs_brachy is in the $PATH
    if (QStandardPaths::findExecutable("egs_brachy") == ""){
        // no egs_brachy on the $PATH
        eb_exe = QDir::cleanPath(parent->data->eh_location + "/bin/" + parent->data->my_machine + "/egs_brachy");
        console->outputArea->insertPlainText("Using egs_brachy exe at " + eb_exe + "\n");
    } else {
        console->outputArea->insertPlainText("Using egs_brachy exe at $PATH/" + eb_exe + "\n");
    }

    QString process_command;
	if (njobBox->currentIndex() == 0) { // Interactive
		process_command = eb_exe + " -i " + ebName;
    } 
	else {                              // Parallel
		process_command = parent->data->ep_location + " -n" + njobBox->currentText() 
                        + " -d5 -f -v -c \"" + eb_exe +" -i " + ebName + "\"";
    }
    ebProcess->start(process_command);
}

void ebInterface::saveEB() {
	// Is there currently a selected phantom, source, and transformation file
	if (parent->phantomListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "phantom error",
        tr("No phantom selected."));
		return;
	}
	if (parent->sourceListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "source error",
        tr("No source selected."));
		return;
	}
	if (parent->transformationListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "transformation error",
        tr("No transformation file selected."));
		return;
	}
	
	// Create the egsinp file
	QString egsinpPath = QFileDialog::getSaveFileName(this, tr("Save egs_brachy Input File"), ".", tr("egs input (*.egsinp)"));
	
	if (egsinpPath.length() < 1) // No selection
		return;
		
	if (!egsinpPath.endsWith(".egsinp"))
		egsinpPath += ".egsinp";
	
	QFile egsinpFile(egsinpPath);
	if (egsinpFile.exists()) {
		if (QMessageBox::Yes == QMessageBox::question(this, "Name already found",
			tr("An egsinp file named ") + ebName + tr(" already exists.  Would you like to overwrite it?"))) {
			// Delete file
			egsinpFile.remove();
		}
		else { // They did not proceed
			return;
		}
	}
	
    if (!egsinpFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
		QMessageBox::information(0, "egsinp file error",
        tr("Failed to create file:\n")
		+ egsinpPath + "\n" +
		tr("for simulations."));
        return;
	}
	
	if (parent->populateEgsinp()) // Build egsinp
		return; // Quit if error was encountered
	
	QTextStream output(&egsinpFile);
	output << parent->egsinp->buildInput();
}

void ebInterface::saveLogEB() {
	QString filePath = QFileDialog::getSaveFileName(this, tr("Save File"), ".", tr("egs_brachy log file (*.egslog)"));
	
	if (filePath.length() < 1) // No name selected
		return;
	
	if (!filePath.endsWith(".egslog")) // Doesn't have the right extension
		filePath += ".egslog";
		
	QFile egslogFile(filePath);
	
	if (!egslogFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
		QMessageBox::warning(0, "File error",
		tr("Failed to open the egslog file for saving.  Aborting"));	
		return;
	}
	
	QTextStream out(&egslogFile);
	out << console->outputArea->toPlainText();
	egslogFile.close();
}

void ebInterface::runEV() {
	// Is there currently a selected phantom, source, and transformation file
	if (parent->phantomListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "phantom error",
        tr("No phantom selected."));
		return;
	}
	if (parent->sourceListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "source error",
        tr("No source selected."));
		return;
	}
	if (parent->transformationListView->selectedItems().size() != 1) {
		QMessageBox::information(0, "transformation error",
        tr("No transformation file selected."));
		return;
	}
	
	// Quit if egs_view is running
	if (evProcess->state() != 0) {// evProcess is already running something
		QMessageBox::information(0, "egs_view error",
        tr("Program egs_view is already running, please close before starting new instance."));
		return;
	}
	
	// Create the egsinp file
	QString egsinp_path = parent->data->eb_location + "/" + ebName + ".preview.egsinp";
	QFile egsinpFile(egsinp_path);
	egsinpFile.remove();
	
    if (!egsinpFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
		QMessageBox::information(0, "egsinp file error",
        tr("Failed to create file:\n") + egsinp_path + "\n" + tr("for simulations."));
        return;
	}
	
	if (parent->populateEgsinp()) // Build egsinp
		return; // Quit if error was encountered
	
	QTextStream output(&egsinpFile);
	output << parent->egsinp->buildInput();
	
	evProcess->setWorkingDirectory(parent->data->eb_location); // Go to eb directory
	
	if (njobBox->currentIndex() == 0) // Interactive
		evProcess->start(QString("egs_view ") + ebName + ".preview.egsinp");
}

QString exitStatusToString(QProcess::ExitStatus status) {
    switch (status) {
        case QProcess::NormalExit:
            return QStringLiteral("NormalExit");
        case QProcess::CrashExit:
            return QStringLiteral("CrashExit");
        default:
            return QStringLiteral("Unknown");
    }
}

static QString processErrorToString(QProcess::ProcessError error) {
    switch (error) {
        case QProcess::FailedToStart:
            return QStringLiteral("FailedToStart");
        case QProcess::Crashed:
            return QStringLiteral("Crashed");
        case QProcess::Timedout:
            return QStringLiteral("Timedout");
        case QProcess::WriteError:
            return QStringLiteral("WriteError");
        case QProcess::ReadError:
            return QStringLiteral("ReadError");
        default:
            return QStringLiteral("UnknownError");
    }
}

static void appendConsoleText(consoleWindow* console, const QString& text) {
    if (!console || !console->outputArea || text.isEmpty())
        return;
    console->outputArea->moveCursor(QTextCursor::End);
    console->outputArea->insertPlainText(text);
    console->outputArea->moveCursor(QTextCursor::End);
}

static QString recentNonEmptyLines(const QString& text, int maxLines = 25) {
    const QStringList allLines = text.split('\n');
    QStringList nonEmpty;
    for (const QString& line : allLines) {
        if (!line.trimmed().isEmpty())
            nonEmpty.append(line);
    }
    if (nonEmpty.size() > maxLines)
        nonEmpty = nonEmpty.mid(nonEmpty.size() - maxLines);
    return nonEmpty.join('\n');
}

static void showDiagnosticMessage(QWidget* parent, QMessageBox::Icon icon,
                                  const QString& title, const QString& text,
                                  const QString& details = QString()) {
    QMessageBox msgBox(icon, title, text, QMessageBox::Ok, parent);
    if (!details.isEmpty())
        msgBox.setDetailedText(details);
    msgBox.exec();
}

static void removeFileRelaxingPermissions(const QString& path) {
    QFile f(path);
    if (!f.remove()) {
        f.setPermissions(f.permissions() | QFileDevice::WriteOwner | QFileDevice::WriteUser);
        f.remove();
    }
}

static bool moveFileSafely(const QString& srcPath, const QString& destPath, QString* errorOut) {
    if (errorOut)
        errorOut->clear();
    const QFileInfo srcInfo(srcPath);
    if (!srcInfo.exists() || !srcInfo.isFile()) {
        if (errorOut)
            *errorOut = QString("Source file not found: ") + srcPath;
        return false;
    }
    const QFileInfo destInfo(destPath);
    if (!srcInfo.canonicalFilePath().isEmpty() &&
        srcInfo.canonicalFilePath() == destInfo.canonicalFilePath()) {
        return true;
    }

    const QString pidTag = QString::number(QCoreApplication::applicationPid());
    const QString tmpPath = destPath + QStringLiteral(".ebgui_tmp_") + pidTag;
    const QString bakPath = destPath + QStringLiteral(".ebgui_bak_") + pidTag;
    removeFileRelaxingPermissions(tmpPath);
    removeFileRelaxingPermissions(bakPath);

    QFile srcFile(srcPath);
    if (!srcFile.copy(tmpPath)) {
        removeFileRelaxingPermissions(tmpPath);
        if (errorOut)
            *errorOut = QString("Failed to copy %1 to %2: %3").arg(srcPath, destPath, srcFile.errorString());
        return false;
    }

    const bool hadExistingDest = destInfo.exists() || destInfo.isSymLink();
    if (hadExistingDest) {
        QFile destFile(destPath);
        if (!destFile.rename(bakPath)) {
            removeFileRelaxingPermissions(tmpPath);
            if (errorOut)
                *errorOut = QString("Could not replace existing file %1: %2").arg(destPath, destFile.errorString());
            return false;
        }
    }

    QFile tmpFile(tmpPath);
    if (!tmpFile.rename(destPath)) {
        const QString renameErr = tmpFile.errorString();
        removeFileRelaxingPermissions(tmpPath);
        if (hadExistingDest)
            QFile::rename(bakPath, destPath);
        if (errorOut)
            *errorOut = QString("Failed to move staged file into place (%1): %2").arg(destPath, renameErr);
        return false;
    }

    if (hadExistingDest)
        removeFileRelaxingPermissions(bakPath);

    if (!QFile::remove(srcPath)) {
        if (errorOut)
            *errorOut = QString("Copied to %1, but could not remove source file: %2").arg(destPath, srcPath);
    }
    return true;
}

static bool isParallelWorkerFile(const QString& fileName, const QString& ebName) {
    const QString prefix = ebName + QStringLiteral("_w");
    if (!fileName.startsWith(prefix))
        return false;
    auto idx = prefix.size();
    int digits = 0;
    while (idx < fileName.size() && fileName.at(idx).isDigit()) {
        ++idx;
        ++digits;
    }
    return digits > 0 && idx < fileName.size() && fileName.at(idx) == '.';
}

static QString readLogTail(const QString& filePath, qint64 maxBytes = 65536) {
    QFile logFile(filePath);
    if (!logFile.open(QIODevice::ReadOnly))
        return QString();
    bool seeked = false;
    const qint64 fileSize = logFile.size();
    if (fileSize > maxBytes) {
        logFile.seek(fileSize - maxBytes);
        seeked = true;
    }
    QByteArray raw = logFile.read(maxBytes);
    if (seeked) {
        const auto firstNewline = raw.indexOf('\n');
        if (firstNewline >= 0)
            raw.remove(0, firstNewline + 1);
    }
    return QString::fromLocal8Bit(raw);
}

static bool logTailHasFailureIndicator(const QString& tailText) {
    return tailText.contains(QStringLiteral("fatal"), Qt::CaseInsensitive)
        || tailText.contains(QStringLiteral("*** error"), Qt::CaseInsensitive)
        || tailText.contains(QStringLiteral("error:"), Qt::CaseInsensitive)
        || tailText.contains(QStringLiteral("exceeded maximum number of geometry errors"), Qt::CaseInsensitive)
        || tailText.contains(QStringLiteral("segmentation fault"), Qt::CaseInsensitive)
        || tailText.contains(QStringLiteral("cannot open"), Qt::CaseInsensitive)
        || tailText.contains(QStringLiteral("failed to"), Qt::CaseInsensitive);
}

static bool logTailIndicatesNormalCompletion(const QString& tailText) {
    return tailText.contains(QStringLiteral("End of run"), Qt::CaseInsensitive)
        || tailText.contains(QStringLiteral("Finished simulation"), Qt::CaseInsensitive);
}

static QString collectParallelWorkerDiagnostics(const QString& ebLocation, const QString& ebName,
                                                int* uncombinedDoseCountOut) {
    // Scan ebLocation plus 1-level egsrun_*_<ebName>_* temp dirs (where crashed workers leave logs)
    QStringList searchDirs;
    searchDirs << ebLocation;
    QDir baseDir(ebLocation);
    const QFileInfoList runDirs = baseDir.entryInfoList(
        {QStringLiteral("egsrun_*_") + ebName + QStringLiteral("_*")},
        QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time);
    for (const QFileInfo& dirInfo : runDirs)
        searchDirs << dirInfo.absoluteFilePath();

    int uncombinedCount = 0;
    QDirIterator workerDoses(ebLocation, {"*.3ddose", "*.3ddose.gz"}, QDir::Files);
    while (workerDoses.hasNext()) {
        workerDoses.next();
        if (isParallelWorkerFile(workerDoses.fileName(), ebName))
            ++uncombinedCount;
    }
    if (uncombinedDoseCountOut)
        *uncombinedDoseCountOut = uncombinedCount;

    QString fatalLogPath, fatalLogTail;
    QDateTime fatalLogTime;
    QString incompleteLogPath, incompleteLogTail;
    QDateTime incompleteLogTime;
    QString fallbackLogPath, fallbackLogTail;
    QDateTime fallbackLogTime;

    for (const QString& dirPath : searchDirs) {
        QDirIterator workerLogs(dirPath, {"*.egslog"}, QDir::Files);
        while (workerLogs.hasNext()) {
            workerLogs.next();
            if (!isParallelWorkerFile(workerLogs.fileName(), ebName))
                continue;
            const QString filePath = workerLogs.filePath();
            const QDateTime modTime = workerLogs.fileInfo().lastModified();
            const QString tailText = readLogTail(filePath);
            if (tailText.trimmed().isEmpty())
                continue;
            if (fallbackLogPath.isEmpty() || modTime > fallbackLogTime) {
                fallbackLogPath = filePath;
                fallbackLogTail = tailText;
                fallbackLogTime = modTime;
            }
            if (logTailHasFailureIndicator(tailText)) {
                if (fatalLogPath.isEmpty() || modTime > fatalLogTime) {
                    fatalLogPath = filePath;
                    fatalLogTail = tailText;
                    fatalLogTime = modTime;
                }
            }
            else if (!logTailIndicatesNormalCompletion(tailText)) {
                if (incompleteLogPath.isEmpty() || modTime > incompleteLogTime) {
                    incompleteLogPath = filePath;
                    incompleteLogTail = tailText;
                    incompleteLogTime = modTime;
                }
            }
        }
    }

    const QString chosenPath = !fatalLogPath.isEmpty() ? fatalLogPath
                             : (!incompleteLogPath.isEmpty() ? incompleteLogPath : fallbackLogPath);
    const QString chosenTail = !fatalLogPath.isEmpty() ? fatalLogTail
                             : (!incompleteLogPath.isEmpty() ? incompleteLogTail : fallbackLogTail);
    if (chosenPath.isEmpty())
        return QString();

    const QString tail = recentNonEmptyLines(chosenTail, 25);
    if (tail.isEmpty())
        return QString();
    const QString relLabel = baseDir.relativeFilePath(chosenPath);
    return QStringLiteral("=== Parallel worker log: ") + relLabel
           + QStringLiteral(" ===\n") + tail;
}

void ebInterface::handleEBError(QProcess::ProcessError error) {
    if (error == QProcess::Crashed && ebKillFlag)
        return;

    QString launchedCmd = ebProcess->program();
    if (!ebProcess->arguments().isEmpty())
        launchedCmd += QStringLiteral(" ") + ebProcess->arguments().join(QStringLiteral(" "));

    appendConsoleText(console,
        QStringLiteral("\nProcess error (") + processErrorToString(error)
        + QStringLiteral("): ") + ebProcess->errorString()
        + (launchedCmd.isEmpty() ? QString() : QStringLiteral("\nCommand: ") + launchedCmd)
        + QStringLiteral("\n"));

    if (error == QProcess::FailedToStart) {
        showDiagnosticMessage(this, QMessageBox::Warning, tr("egs_brachy error"),
            tr("Failed to start the egs_brachy simulation ") + ebName + tr(".\n\nError: ")
            + ebProcess->errorString()
            + (launchedCmd.isEmpty() ? QString() : tr("\nCommand: ") + launchedCmd)
            + tr("\nWorking directory: ") + parent->data->eb_location
            + tr("\n\nVerify that egs_brachy (and egs-parallel for parallel runs) is installed and executable."));
    }
}

void ebInterface::finishEB(int code, QProcess::ExitStatus status) {
	const QString stdoutData = QString::fromLocal8Bit(ebProcess->readAllStandardOutput());
	const QString stderrData = QString::fromLocal8Bit(ebProcess->readAllStandardError());

	appendConsoleText(console, stdoutData);
	appendConsoleText(console, stderrData);
	appendConsoleText(console, QStringLiteral("\nExit code: ") + QString::number(code)
	                           + QStringLiteral("\nStatus: ") + exitStatusToString(status) + QStringLiteral("\n"));

	if (ebKillFlag) {
		ebKillFlag = false;
		QMessageBox::information(this, tr("egs_brachy killed"),
		tr("The egs_brachy simulation ") + ebName + tr(" has been killed."));
		return;
	}
	else if (status != QProcess::NormalExit || code != 0) {
		const QString tailLog = recentNonEmptyLines(console->outputArea->toPlainText());
		showDiagnosticMessage(this, QMessageBox::Warning, tr("egs_brachy error"),
			tr("The egs_brachy simulation ") + ebName + tr(" failed to run successfully.")
			+ tr("\nExit code: ") + QString::number(code)
			+ tr(" (") + exitStatusToString(status) + tr(")")
			+ tr("\n\nSee Details or the console window for output."), tailLog);
		return;
	}
	
	// If successful, copy 3ddose files to local database
	const QString destDir = parent->data->gui_location + "/database/dose/";
	if (!QDir().mkpath(destDir)) {
		QMessageBox::warning(this, tr("egs_brachy output error"),
		tr("The egs_brachy simulation ") + ebName + tr(" finished, but eb_gui could not create output directory:\n")
		+ destDir + tr("\n\nSimulation files were left in:\n") + parent->data->eb_location);
		return;
	}

	QStringList doseNames;
	QStringList copyErrors;
	bool doseFound = false;
	bool doseCopied = false;
	QDirIterator doseFiles(parent->data->eb_location, {"*.3ddose","*.3ddose.gz"}, QDir::Files);
	while (doseFiles.hasNext()) {
		doseFiles.next();
		const QString fileName = doseFiles.fileName();
		if (fileName.startsWith(ebName + ".")) {
			doseFound = true;
			QString copyErr;
			if (moveFileSafely(doseFiles.filePath(), destDir + fileName, &copyErr)) {
				doseNames << fileName;
				doseCopied = true;
				const auto existingIdx = parent->data->localNameDoses.indexOf(fileName);
				if (existingIdx < 0) {
					parent->data->localNameDoses << fileName;
					parent->data->localDirDoses << destDir;
				}
				else if (existingIdx < parent->data->localDirDoses.size()) {
					parent->data->localDirDoses[existingIdx] = destDir;
				}
				if (!copyErr.isEmpty())
					copyErrors << copyErr;
			}
			else {
				copyErrors << copyErr;
			}
		}
	}
	
	if (doseCopied) {
		// Only move egsinp and egslog files when dose output was successfully collected
		QDirIterator logFiles(parent->data->eb_location, {"*.egsinp","*.egslog"}, QDir::Files);
		while (logFiles.hasNext()) {
			logFiles.next();
			const QString fileName = logFiles.fileName();
			if (fileName.startsWith(ebName + ".egs")) {
				QString copyErr;
				if (moveFileSafely(logFiles.filePath(), destDir + fileName, &copyErr)) {
					doseNames << fileName;
					if (!copyErr.isEmpty())
						copyErrors << copyErr;
				}
				else {
					copyErrors << copyErr;
				}
			}
		}

		parent->doseRepopulate();
		const QString fileHeader = (doseNames.size() > 1) ? tr("Files:\n   - ") : tr("File:\n   - ");
		QString msg = tr("The egs_brachy simulation ") + ebName + tr(" finished successfully.\n")
		              + fileHeader + doseNames.join("\n   - ")
		              + tr("\ncopied to local repository.");
		if (copyErrors.isEmpty()) {
			QMessageBox::information(this, tr("egs_brachy simulation complete"), msg);
		}
		else {
			showDiagnosticMessage(this, QMessageBox::Warning, tr("egs_brachy simulation complete (with warnings)"),
				msg + tr("\n\nSome files could not be moved cleanly; see Details."), copyErrors.join("\n"));
		}
	}
	else if (doseFound) {
		showDiagnosticMessage(this, QMessageBox::Warning, tr("egs_brachy output error"),
			tr("The egs_brachy simulation ") + ebName + tr(" produced dose files, but they could not be moved to the local repository.")
			+ tr("\n\nOriginal files were kept in:\n") + parent->data->eb_location
			+ tr("\nSee Details for file error messages."), copyErrors.join("\n"));
	}
	else {
		int uncombinedWorkers = 0;
		const QString workerDiag = collectParallelWorkerDiagnostics(parent->data->eb_location, ebName, &uncombinedWorkers);
		QString summary = tr("The egs_brachy simulation ") + ebName
		                  + tr(" exited with code 0, but no combined .3ddose/.3ddose.gz output was found in:\n")
		                  + parent->data->eb_location + tr("\nExpected prefix: ") + ebName + tr(".*");
		if (uncombinedWorkers > 0) {
			summary += tr("\n\nDetected ") + QString::number(uncombinedWorkers)
			           + tr(" uncombined parallel worker dose file(s) (") + ebName
			           + tr("_w*). One or more parallel jobs likely failed or did not combine; files were left in place for inspection.");
		}
		summary += tr("\n\nSee Details or the console window for diagnostic output.");

		QStringList detailSections;
		if (!workerDiag.isEmpty())
			detailSections << workerDiag;
		const QString consoleTail = recentNonEmptyLines(console->outputArea->toPlainText());
		if (!consoleTail.isEmpty())
			detailSections << (QStringLiteral("=== Console output ===\n") + consoleTail);
		showDiagnosticMessage(this, QMessageBox::Warning, tr("egs_brachy output missing"),
			summary, detailSections.join(QStringLiteral("\n\n")));
	}
}

void ebInterface::killEB() {
	if (ebProcess->state() != QProcess::NotRunning) {
		ebKillFlag = true;
		// Kill interactive
		ebProcess->kill();
	}
}

void ebInterface::writeOutputToConsole() {
	while (ebProcess->canReadLine()) {
		appendConsoleText(console, QString::fromLocal8Bit(ebProcess->readLine()));
	}
}