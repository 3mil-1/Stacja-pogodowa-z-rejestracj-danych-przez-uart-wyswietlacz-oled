#include <iostream>
#include <vector>
#include <fstream>
#include <cstdint>
#include <memory>
#include <windows.h>
class Ramka{
    protected:
    std::vector<uint8_t> ramka_;
    Ramka (const std::vector<uint8_t>& ramka):ramka_(ramka){}
    uint16_t sklej_dwie(std::size_t indeks)const{
        return(static_cast<uint16_t> (ramka_[indeks]) |static_cast<uint16_t>(ramka_[indeks+1])<<8);
    }
    uint32_t sklej_cztery(std::size_t indeks)const{
        return(static_cast<uint32_t>(ramka_[indeks])| static_cast<uint32_t>(ramka_[indeks+1])<<8|static_cast<uint32_t>(ramka_[indeks+2])<<16|static_cast<uint32_t>(ramka_[indeks+3])<<24);
    }
    
    public:
    uint8_t typ()const{return ramka_[1];}
    uint8_t numer()const{return ramka_[2];}
    uint32_t czas()const{return sklej_cztery(3);}
    virtual double wartosc() const = 0;
    virtual std::string jednostka() const = 0;
    virtual ~Ramka() = default;
    void wypisz(std::ostream& wyjscie){
        wyjscie<<wartosc()<<" "<<jednostka()<<"\n";
    }

};
class Ramka_temp : public Ramka  {
    public:
    Ramka_temp (const std::vector<uint8_t>& ramka):Ramka(ramka){}
    double wartosc()const{return(static_cast<double>(static_cast<int16_t>(sklej_dwie(8))) / 100.0);}
    std::string jednostka()const{return("stopnie C");}
};
class Ramka_wilg : public Ramka{
    public:
    Ramka_wilg(const std::vector<uint8_t>& ramka):Ramka(ramka){}
    double wartosc() const{return(static_cast<double>((sklej_dwie(8)))/100.0);}
    std::string jednostka()const{return("wilgotnosc");}
};
class Ramka_cisn : public Ramka{
    public:
    Ramka_cisn(const std::vector<uint8_t>& ramka):Ramka(ramka){}
    double wartosc() const {return(static_cast<double>(sklej_cztery(8))/100.0);}
    std::string jednostka()const{return("hPa");}
};

void wypisz_i_zapisz(const std::vector<std::unique_ptr<Ramka>>& gotowe_ramki){
    std::ofstream log("log.txt");
    for(const auto&a:gotowe_ramki){
        a->wypisz(log);
        a->wypisz(std::cout);
    }
}
class maszynastanow{
    enum class Stan{
        oczekiwanie,
        typ_sprawdz,
        nic,
        dane,
        suma
    };
    std::vector<uint8_t> gotowe;
    uint8_t suma = 0;
    Stan stan = Stan::oczekiwanie;
    uint8_t dlugosc=0;
    std::vector<std::unique_ptr<Ramka>> gotowe_ramki;
    void reset(){
        suma = 0;
        gotowe.clear();
        dlugosc = 0;
        stan = Stan::oczekiwanie;

    }
    void ustawAA(){
        suma = 0;
        gotowe.clear();
        gotowe.push_back(0xAA);
        stan = Stan::typ_sprawdz;
    }
    void jakby_co(){
        std::vector<uint8_t> kopia_bufora = gotowe;
        reset();
        for (uint8_t a=1;a<kopia_bufora.size();a++){
            podaj_bajt(kopia_bufora[a]);
        }


    }

    public:
    const std::vector<std::unique_ptr<Ramka>>& pobierz_ramki() const {
    return gotowe_ramki;}
    void podaj_bajt(uint8_t b){
        switch (stan){
        case(Stan::oczekiwanie):
            if (b ==0xAA){
                ustawAA();
                break;
            }
            break;
        
        case(Stan::typ_sprawdz):
            if(b==0x01||b==0x02||b==0x03){
                gotowe.push_back(b);
                suma = suma+b;
                stan = Stan::nic;
                break;
            }
            else if(b==0xAA){
                ustawAA();
                break;
            }
            else{
                reset();
                break;
            }
    
        case(Stan::nic):
            if (gotowe.size()==7){
                gotowe.push_back(b);
                suma = suma+b;
                stan = Stan::dane;
                break;
            }
            gotowe.push_back(b);
            suma = suma+b;
            break;
        
        case(Stan::dane):
            gotowe.push_back(b);
            suma = suma+b;
            dlugosc++;
            if (dlugosc==gotowe[7]){
                
                stan = Stan::suma;
                dlugosc=0;
            
            }
            break;
        
        case(Stan::suma):
            gotowe.push_back(b);
            if(b==suma){
                switch(gotowe[1]){
                    case(0x01):
                        gotowe_ramki.push_back(std::make_unique<Ramka_temp>(gotowe));
                        gotowe_ramki.back()->wypisz(std::cout);
                        reset();
                        break;
                    case(0x02):
                        gotowe_ramki.push_back(std::make_unique<Ramka_wilg>(gotowe));
                        gotowe_ramki.back()->wypisz(std::cout);
                        reset();
                        break;
                    case(0x03):
                       gotowe_ramki.push_back(std::make_unique<Ramka_cisn>(gotowe));
                       gotowe_ramki.back()->wypisz(std::cout);
                        reset();
                        break;   
                }
            }
            else{
                jakby_co();
            }
            
        
    }

    
    

}

};
int main() {
    // 1. Otwórz port COM6 (prefiks "\\\\.\\" wymagany przez Windows dla portów COM)
    HANDLE port = CreateFileA("\\\\.\\COM6", GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (port == INVALID_HANDLE_VALUE) {
        std::cerr << "Nie moge otworzyc COM6 (upewnij sie, ze PuTTY jest zamkniete!)\n";
        return 1;
    }

    // 2. Ustaw parametry transmisji (dokładnie te same co klikałeś w PuTTY!)
    DCB dcb = {};
    dcb.DCBlength = sizeof(dcb);
    GetCommState(port, &dcb);
    dcb.BaudRate = CBR_115200;  // prędkość 115200
    dcb.ByteSize = 8;           // 8 bitów danych
    dcb.StopBits = ONESTOPBIT;  // 1 bit stopu
    dcb.Parity   = NOPARITY;    // brak bitu parzystości
    SetCommState(port, &dcb);

    // 3. Ustaw krótkie timeouty, żeby ReadFile nie wisiało w nieskończoność
    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout        = 50;
    timeouts.ReadTotalTimeoutConstant   = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    SetCommTimeouts(port, &timeouts);

    // 4. Pętla główna: czytaj bajty z USB i karm swoją maszynę stanów!
    maszynastanow dekoder;
    uint8_t buf[64];
    DWORD przeczytano = 0;

    std::cout << "Nasluchuje COM6... (Ctrl+C zeby przerwac)\n";
    while (true) {
        if (ReadFile(port, buf, sizeof(buf), &przeczytano, nullptr) && przeczytano > 0) {
            for (DWORD i = 0; i < przeczytano; ++i) {
                dekoder.podaj_bajt(buf[i]);
            }
        }
    }

    CloseHandle(port);
}