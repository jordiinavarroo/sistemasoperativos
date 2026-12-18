#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <functional>
#include <QApplication>
#include <QPushButton>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QPainter>

using namespace std;

const int kMax = 2000;
const int kMin = 100;

struct memory{
	int begin;
	string name;
	int size;
	int time;
};

struct readingProcess{
	string name;
	int arrival;
	int size;
	int time;
};

int round(int i){
	return ((i + kMin - 1) / kMin) * kMin;
}

bool readFile(string fileName, vector<readingProcess> &processes){
	ifstream file(fileName);
	bool ok = false;
	readingProcess process;
	if(file.is_open()){
		ok = true;
		while(file >> process.name >> process.arrival >> process.size >> process.time){
			process.size = round(process.size);
			if(process.size <= 0 || process.size > kMax || process.time <= 0){
				cout << process.name << " con parametros incorrectos." << endl;
			} else{
				processes.push_back(process);
			}
		}
	}
	return ok;
}

void printFile(ostream &fileOut, int i, const vector<memory> &size){
	fileOut << i;
	for(memory memory : size){
		fileOut << " [" << memory.begin << " ";
		if(memory.name == ""){
			fileOut << "hueco";
		}
		else{
			fileOut << memory.name;
		}
		fileOut << " " << memory.size << "]" << " salto de línea";
	}
	fileOut << endl;
}

int lookForPos(const vector<memory> &memories, const readingProcess &processes, int input){
	int pos = -1;
	for(int i = 0; i < memories.size(); i++){
		if(memories[i].name == "" && processes.size <= memories[i].size){
			if(input == 1) {
				if(pos == -1 || memories[i].size < memories[pos].size){
					pos = i;
				}
			} else {
				if(pos == -1 || memories[i].size > memories[pos].size){
					pos = i;
				}
			}
		}
	}
	return pos;
}

bool flush(vector<memory> &memory){
	int i = 0;
	bool finished = false;

	do {
		if(memory[i].time != 0){
			memory[i].time--;
			if(memory[i].time == 0){
				finished = true;
				memory[i].name = "";
			}
		}
		if(memory[i].name == "" && i > 0 && memory[i-1].name == ""){
			memory[i-1].size += memory[i].size;
			memory.erase(memory.begin() + i);
		} else {
			i++;
		}
	} while (i < memory.size());
	return finished;
}

void asign(vector<readingProcess> processes, int input){
	int time, i, pos;
	bool diff;
	memory nw;
	vector<memory> memories;
	ofstream fileOut("particiones.txt");

	if(fileOut.is_open()){
		memories.push_back({0, "", kMax, 0});
		time = 0;
		diff = true;
		while(!processes.empty() || !(memories.size() == 1 && memories[0].name == "")){
			i = 0;
			while(i < processes.size()){
				if(processes[i].arrival <= time){
					pos = lookForPos(memories, processes[i], input);
					if(pos == -1){
						i++;
					} else {
						if(memories[pos].size > processes[i].size){
							nw.begin = memories[pos].begin + processes[i].size;
							nw.name = "";
							nw.size = memories[pos].size - processes[i].size;
							nw.time = 0;
							memories.insert(memories.begin() + pos + 1, nw);
							memories[pos].size = processes[i].size;
						}
						memories[pos].name = processes[i].name;
						memories[pos].time = processes[i].time;
						processes.erase(processes.begin() + i);
						diff = true;
					}
				} else {
					i++;
				}
			}
			if(diff){
				printFile(fileOut, time, memories);
			}
			diff = flush(memories);
			time++;
		}
		printFile(fileOut, time, memories);
		fileOut.close();
	} else {
		cout << "Error al crear particiones.txt" << endl;
	}
}

QPixmap draw(){
	ifstream file("particiones.txt");
	vector<string> lines;
	string line;
	while(getline(file, line)){
		lines.push_back(line);
	}
	QPixmap picture(1060, lines.size() * 30 + 10);
	picture.fill(Qt::white);
	QPainter p(&picture);
	for(int row = 0; row < (int)lines.size(); row++){
		for(char &c : lines[row]){
			if(c == '[' || c == ']') c = ' ';	// "10 [0 OS 200]" -> "10  0 OS 200 "
		}
		istringstream ss(lines[row]);
		int time, begin, size;
		string name;
		int y = 5 + row * 30;
		ss >> time;
		p.drawText(5, y + 17, QString::number(time));
		while(ss >> begin >> name >> size){
			QRect r(50 + begin / 2, y, size / 2, 25);		// 2000 = 1000 pixeles
			if(name == "hueco"){
				p.fillRect(r, Qt::lightGray);
				p.drawText(r, Qt::AlignCenter, QString::number(size));
			} else{
				p.fillRect(r, QColor::fromHsv(hash<string>{}(name) % 360, 120, 240));
				p.drawText(r, Qt::AlignCenter, QString::fromStdString(name));
			}
			p.drawRect(r);
		}
	}
	return picture;
}

int main(int argc, char *argv[]){
	QApplication app(argc, argv);
	vector<readingProcess> processes;
	if(argc != 2){
		cout << "Uso: gestormemoria fileName" << endl;
		return 1;
	} else if(!readFile(argv[1], processes)){
		cout << "Error al leer el fileName " << argv[1] << endl;
		return 1;
	}

	QWidget window;
	QVBoxLayout *layout = new QVBoxLayout(&window);
	QHBoxLayout *buttons = new QHBoxLayout;
	QPushButton *best = new QPushButton("Mejor hueco");
	QPushButton *worst = new QPushButton("Peor hueco");
	QPushButton *quit = new QPushButton("Salir");
	QLabel *picture = new QLabel("Pulsa Mejor hueco o Peor hueco");
	QScrollArea *scroll = new QScrollArea;
	buttons->addWidget(best);
	buttons->addWidget(worst);
	buttons->addWidget(quit);
	scroll->setWidget(picture);
	scroll->setWidgetResizable(true);
	picture->setAlignment(Qt::AlignTop | Qt::AlignLeft);
	layout->addLayout(buttons);
	layout->addWidget(scroll);

	QObject::connect(best, &QPushButton::clicked, [&](){ asign(processes, 1); picture->setPixmap(draw()); });
	QObject::connect(worst, &QPushButton::clicked, [&](){ asign(processes, 0); picture->setPixmap(draw()); });
	QObject::connect(quit, &QPushButton::clicked, &app, &QApplication::quit);

	window.setWindowTitle("Gestor de memoria");
	window.resize(1100, 750);
	window.show();
	return app.exec();
}
