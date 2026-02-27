#include <iostream>
#include <thread>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <chrono>

std::vector<int> buffer;
const int TAM_BUFFER = 10;

class Semaforo {
private:
    int valor;
    std::mutex mtx;
    std::condition_variable cv;

public:
    Semaforo(int v) : valor(v) {}

    void wait() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]() { return valor > 0; });
        valor--;
    }

    void signal() {
        std::unique_lock<std::mutex> lock(mtx);
        valor++;
        cv.notify_one();
    }
};

// Semáforos clássicos
Semaforo mutex(1);
Semaforo cheio(0);
Semaforo vazio(TAM_BUFFER);

std::mutex cout_mutex;

void produtor() {
    std::srand(std::time(nullptr));

    while (true) {
        int numero = std::rand() % 100;

        vazio.wait();     // espera espaço
        mutex.wait();     // entra na região crítica

        buffer.push_back(numero);

        {
            std::lock_guard<std::mutex> lock(cout_mutex);
            std::cout << "Produziu: " << numero << std::endl;
        }

        mutex.signal();   // sai da região crítica
        cheio.signal();   // sinaliza item disponível

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

void consumidor() {
    while (true) {
        cheio.wait();     // espera item
        mutex.wait();     // entra na região crítica

        int valor = buffer.front();
        buffer.erase(buffer.begin());

        {
            std::lock_guard<std::mutex> lock(cout_mutex);
            std::cout << "Consumiu: " << valor << std::endl;
        }

        mutex.signal();   // sai da região crítica
        vazio.signal();   // sinaliza espaço livre

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

int main() {
    std::thread p(produtor);
    std::thread c(consumidor);

    p.join();
    c.join();
}