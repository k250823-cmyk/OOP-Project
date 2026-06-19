#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <ctime>
using namespace std;

//array size constants
const int MAX_ROOMS = 20;
const int MAX_GUESTS = 100;
const int MAX_BOOKINGS = 100;	
const int MAX_BILLS = 100;
const int MAX_STAFF = 10;
const int MAX_SVCS = 5;
const int LOG_CAP = 30;

//custom exception classes
//HotelException is the base for all errors in this system
//it inherits from the standard exception class so it can be caught with catch(exception &e) if needed
class HotelException : public exception{
    string msg;
	public:
	    explicit HotelException(const string &m) : msg(m) {}

	    //it must return const char* (a C-style string), not a C++ string object

	    const char *what() const noexcept override { return msg.c_str(); }
};

//this lets us throw specific readable errors without rewriting the message each time

class RoomUnavailableEx : public HotelException{
	public:
	    explicit RoomUnavailableEx(int n) : HotelException("Room " + to_string(n) + " is not available!") {}
};

class NotFoundException : public HotelException{
	public:
	    explicit NotFoundException(const string &id) : HotelException("Record not found: " + id) {}
};

class AuthException : public HotelException{
	public:
	    AuthException() : HotelException("Incorrect password!") {}
};

class InputException : public HotelException{
	public:
	    explicit InputException(const string &field) : HotelException("Invalid input for: " + field) {}
};

//template class: fixed-size Stack

template <typename T, int CAP>
class Stack {
    T data[CAP];
    int topIdx;
	public:
	    Stack() : topIdx(-1) {}
	    void push(const T &val) {

	        if (topIdx >= CAP - 1) { topIdx = -1; }
	        data[++topIdx] = val;
	    }

	    T pop() { if (topIdx < 0) throw HotelException("Stack is empty!"); return data[topIdx--]; }
	    bool isEmpty() const { return topIdx < 0; }
	    int size() const { return topIdx + 1; }

	    T get(int i) const { return data[i]; }
};

//template function: print value-type arrays

template <typename T>
void printArray(T arr[], int count) {
    if (count == 0) { cout<<"(No records found)"<<endl; return; }
    for (int i=0; i<count; i++) {
    	arr[i].display();
	}
}

//template function: print pointer arrays (polymorphic)

template <typename T>
void printPtrArray(T *arr[], int count) {
    if (count == 0) { cout<<"(No records found)"<<endl; return; }
    for (int i=0; i<count; i++) {
    	arr[i]->display();
	}
}

//UI class - groups all console input/output helpers in one place

class UI{
	public:
	    static void printLine(char c = '-', int w = 58) {
	        for (int i=0; i<w; i++) {
	        	cout<<c;
			}
	        cout<<endl;
	    }
	    static void printHeader(const string &title) {
	        printLine('=');

	        int pad = (58 - (int)title.size()) / 2;
	        if (pad < 0) pad = 0;
	        for (int i=0; i<pad; i++) {
	        	cout<<' ';
			}
	        cout<<title<<endl;
	        printLine('=');
	    }
	    static int readInt(const string &prompt) {
	        cout<<prompt;
	        string s;
	        getline(cin, s);

	        try { return stoi(s); }
	        catch (...) { throw InputException(prompt); }
	    }
	    static double readDouble(const string &prompt) {
	        cout<<prompt;
	        string s;
	        getline(cin, s);

	        try { return stod(s); }
	        catch (...) { throw InputException(prompt); }
	    }
	    static string readStr(const string &prompt) {
	        cout<<prompt;
	        string s;
	        getline(cin, s);
	        if (s.empty()) { throw InputException(prompt); }
	        return s;
	    }
};

//Date Class
class Date{
    int day, month, year;
	public:
	    Date(int d = 1, int m = 1, int y = 2024) : day(d), month(m), year(y) {
	        if (month < 1 || month > 12) throw InputException("Month (must be 1-12)");
	        if (day < 1 || day > 31) throw InputException("Day (must be 1-31)");
	        if (year < 2024) throw InputException("Year (must be >= 2024)");
	    }

	    bool operator<(const Date &o)  const { return toInt() < o.toInt(); }
	    bool operator>(const Date &o)  const { return toInt() > o.toInt(); }
	    bool operator==(const Date &o) const { return toInt() == o.toInt(); }

	    int operator-(const Date &o)  const { return toInt() - o.toInt(); }
	

	    int toInt() const { return year * 10000 + month * 100 + day; }
	
	    string toString() const {

	        ostringstream ss;

	        //setfill('0') fills any empty space with '0' so 5 becomes "05" not " 5"
	        ss<<setw(2)<<setfill('0')<<day<<"/"<<setw(2)<<setfill('0')<<month<<"/"<<year;
	        return ss.str();  //returns the built string e.g. "05/03/2025"
	    }
	
	    static Date today() {

	        time_t t = time(nullptr);

	        tm *lt = localtime(&t);

	        return Date(lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900);
	    }
	
	    static Date readDate(const string &prompt) {
	        cout<<prompt<<" (DD MM YYYY): ";
	        string s;
	        getline(cin, s);

	        istringstream ss(s);
	        int d, m, y;

	        if (!(ss >> d >> m >> y)) throw InputException("Date format");
	        return Date(d, m, y);
	    }
	
	    string serialize() const {
	        return to_string(day) + "," + to_string(month) + "," + to_string(year);
	    }
	
	    static Date deserialize(const string &s) {

	        istringstream ss(s);
	        string tok;
	        int d, m, y;

	        getline(ss, tok, ','); d = stoi(tok);
	        getline(ss, tok, ','); m = stoi(tok);
	        getline(ss, tok, ','); y = stoi(tok);
	        return Date(d, m, y);
	    }
};

//Room class  (abstract base class)
class Room{
	protected:
	    int roomNumber;
	    string roomType;
	    double pricePerNight;
	    bool available;
	    int floor;
	public:
	    Room(int n, const string &t, double p, int f) : roomNumber(n), roomType(t), pricePerNight(p), available(true), floor(f) {}
	    virtual ~Room() {}
	
	    virtual string getAmenities() const = 0;
	    virtual double getExtraCharge() const = 0;
	
	    int getRoomNumber() const { return roomNumber; }
	    string getRoomType() const { return roomType; }
	    double getPricePerNight() const { return pricePerNight; }
	    bool isAvailable() const { return available; }
	    int getFloor() const { return floor; }
	
	    void setAvailable(bool v) { available = v; }
	    void setPrice(double p) {
	        if (p <= 0) throw InputException("Price must be greater than 0");
	        pricePerNight = p;
	    }
	
	    void display() const {

	        cout<<left<<"Room "<<setw(4)<<roomNumber<<"| "<<setw(10)<<roomType<<"| Fl."<<setw(2)<<floor<<"| Rs. "<<setw(7)<<fixed<<setprecision(0)<<pricePerNight<<
				"| "<<(available ? "Available" : "Occupied ")<<"| "<<getAmenities()<<endl;
	    }
};

class StandardRoom : public Room{
	public:
	    StandardRoom(int n, int f) : Room(n, "Standard", 5000, f) {}
	    string getAmenities() const override { return "TV, AC, WiFi"; }
	    double getExtraCharge() const override { return 0; }
};

class DeluxeRoom : public Room{
	public:
	    DeluxeRoom(int n, int f) : Room(n, "Deluxe", 10000, f) {}
	    string getAmenities() const override { return "TV, AC, WiFi, Mini-Bar, Balcony"; }
	    double getExtraCharge() const override { return 1500; }
};

class SuiteRoom : public Room{
	public:
	    SuiteRoom(int n, int f) : Room(n, "Suite", 20000, f) {}
	    string getAmenities() const override { return "TV, AC, WiFi, Jacuzzi, Butler"; }
	    double getExtraCharge() const override { return 5000; }
};

//Guest Class
class Guest{
    string guestID, name, cnic, phone;
    int totalStays;
	public:
	    Guest() : totalStays(0) {}
	    Guest(const string &id, const string &n, const string &c, const string &p) : guestID(id), name(n), cnic(c), phone(p), totalStays(0) {}
	
	    string getGuestID() const { return guestID; }
	    string getName() const { return name; }
	    void addStay() { totalStays++; }
	
	    void display() const{
	        cout<<left<< "ID:"<<setw(8)<<guestID<<" Name:"<<setw(20)<<name<<" CNIC:"<<setw(16)<<cnic<<" Phone:"<<setw(13)<<phone<<" Stays:"<<totalStays<<endl;
	    }
	
	    string serialize() const {
	        return guestID + "|" + name + "|" + cnic + "|" + phone + "|" + to_string(totalStays);
	    }
	
	    static Guest deserialize(const string &line) {

	        //getline with '|' as delimiter splits the line at each pipe character

	        istringstream ss(line);
	        string tok, p[5];
	        int i = 0;
	        while (getline(ss, tok, '|') && i < 5) {
	        	p[i++] = tok;
			}
	        if (i < 5) throw HotelException("Corrupt guest record.");
	        Guest g(p[0], p[1], p[2], p[3]);
	        g.totalStays = stoi(p[4]);
	        return g;
	    }
};

//Service Class
class Service{
    string name;
    double cost;
	public:
	    Service() : name(""), cost(0) {}
	    Service(const string &n, double c) : name(n), cost(c) {}
	    string getName() const { return name; }
	    double getCost() const { return cost; }
	    void display() const {
	        cout<<"    + "<<left<<setw(14)<<name<< "Rs."<<fixed<<setprecision(0)<<cost<<endl;
	    }
};

//Booking Class
class Booking{
    string bookingID, guestID;
    int roomNumber;
    Date checkIn, checkOut;
    bool active;
    Service services[MAX_SVCS];
    int serviceCount;
	public:
	    Booking() : roomNumber(0), checkIn(Date::today()), checkOut(Date::today()), active(false), serviceCount(0) {}
	
	    Booking(const string &bid, const string &gid, int rn, const Date &ci, const Date &co) : bookingID(bid), guestID(gid), roomNumber(rn), checkIn(ci), checkOut(co), active(true), serviceCount(0) 
		{
	    	if (!(ci < co)) throw HotelException("Check-out must be after check-in.");
	    }
	
	    string getBookingID() const { return bookingID;  }
	    string getGuestID() const { return guestID;    }
	    int getRoomNumber() const { return roomNumber;  }
	    bool isActive() const { return active;      }
	
	    int nights() const{
	        //uses the overloaded operator- on Date which subtracts the two toInt() values
	        //returns at least 1 even if dates are somehow equal, to avoid zero-charge bills
	        int n = checkOut - checkIn;
	        return (n > 0) ? n : 1;
	    }
	    void close() { active = false; }
	    
	    void addService(const Service &s) {
	        if (serviceCount < MAX_SVCS) { services[serviceCount++] = s; }
	    }
	
	    double getServiceTotal() const{
	        double total = 0;
	        for (int i=0; i<serviceCount; i++) {
	        	total += services[i].getCost();
			}
	        return total;
	    }
	
	    void display() const {
	        cout<<left<<"BID:"<<setw(8)<<bookingID<<" Guest:"<<setw(8)<<guestID<<" Room:"<<setw(5)<<roomNumber<<" In:"<<setw(12)<<checkIn.toString()<<" Out:"<<setw(12)<<
			checkOut.toString()<<" Nights:"<<setw(3)<<nights()<<(active ? " [ACTIVE]" : " [CLOSED]")<<endl;
	        for (int i=0; i<serviceCount; i++) {
	        	services[i].display();
			}
	    }
	
	    string serialize() const{
	        string s = bookingID + "|" + guestID + "|" + to_string(roomNumber) + "|" + checkIn.serialize() + "|" + checkOut.serialize() + "|" + to_string(active ? 1 : 0) + "|" + to_string(serviceCount);
	        for (int i=0; i<serviceCount; i++) {
	        	s += "|" + services[i].getName() + ":" + to_string(services[i].getCost());
			}
	        return s;
	    }
	
	    static Booking deserialize(const string &line) {

	        istringstream ss(line);
	        string tok, p[20];
	        int i = 0;
	        while (getline(ss, tok, '|') && i < 20) {
	        	p[i++] = tok;	
			}
	        if (i < 7) throw HotelException("Corrupt booking record.");
	        Booking b;
	        b.bookingID = p[0];
	        b.guestID = p[1];
	        b.roomNumber = stoi(p[2]);
	        b.checkIn = Date::deserialize(p[3]);
	        b.checkOut = Date::deserialize(p[4]);
	        b.active = (stoi(p[5]) == 1);
	        b.serviceCount = stoi(p[6]);

	        //find(':') returns the index of the colon; substr splits around it
	        for (int j=0; j<b.serviceCount && (7 + j) < i; j++) {
	            size_t pos = p[7 + j].find(':');
	            b.services[j] = Service(p[7+j].substr(0, pos), stod(p[7+j].substr(pos+1)));
	        }
	        return b;
	    }
};

//Bill Class  (has friend function)
class Bill{
    string billID, bookingID, guestName, roomType;
    int roomNumber;
    double roomCharge, serviceCharge, extraCharge;
    bool paid;

    friend double applyDiscount(Bill &b, double pct);
	public:
	    Bill() : roomNumber(0), roomCharge(0), serviceCharge(0), extraCharge(0), paid(false) {}
	
	    Bill(const string& bi, const string& bk, const string& gn, int rn, const string& rt, double rc, double sc, double ec) : 
			billID(bi), bookingID(bk), guestName(gn), roomType(rt), roomNumber(rn), roomCharge(rc), serviceCharge(sc), extraCharge(ec), paid(false) {}
	
	    string getBillID() const{ return billID; }
	    string getBookingID() const{ return bookingID; }
	    bool isPaid() const{ return paid; }
	    void markPaid() { paid = true; }
	
	    double subtotal() const{ return roomCharge + serviceCharge + extraCharge; }
	    double tax() const{ return subtotal() * 0.16; }
	    double grandTotal() const{ return subtotal() + tax(); }
	
	    void display() const{
	        UI::printLine('=');
	        cout<<"  INVOICE   Bill: "<<billID<<"   Booking: "<<bookingID<<endl;
	        UI::printLine('-');
	        cout<<"  Guest : "<<guestName<<endl;
	        cout<<"  Room  : "<<roomNumber<<" ("<<roomType<<")"<<endl;
	        UI::printLine('-');
	        cout<<fixed<<setprecision(2);
	        cout<<"  Room Charges    : Rs."<<setw(10)<<roomCharge<<endl;
	        cout<<"  Service Charges : Rs."<<setw(10)<<serviceCharge<<endl;
	        cout<<"  Extra Charges   : Rs."<<setw(10)<<extraCharge<<endl;
	        UI::printLine('-');
	        cout<<"  Subtotal        : Rs."<<setw(10)<<subtotal()<<endl;
	        cout<<"  Tax (16%)       : Rs."<<setw(10)<<tax()<<endl;
	        UI::printLine('=');
	        cout<<"  GRAND TOTAL     : Rs."<<setw(10)<<grandTotal()<<endl;
	        cout<<"  Status          : "<<(paid ? "PAID" : "UNPAID")<<endl;
	        UI::printLine('=');
	    }
	
	    string serialize() const {
	        return billID + "|" + bookingID + "|" + guestName + "|" + to_string(roomNumber) + "|" + roomType + "|" + to_string(roomCharge) + "|" + to_string(serviceCharge) + "|" +
	               to_string(extraCharge) + "|" + to_string(paid ? 1 : 0);
	    }
	
	    static Bill deserialize(const string &line) {
	        istringstream ss(line);
	        string tok, p[9];
	        int i = 0;
	        while (getline(ss, tok, '|') && i < 9) {
	        	p[i++] = tok;
			}
	        if (i < 9) throw HotelException("Corrupt bill record.");
	        Bill b(p[0], p[1], p[2], stoi(p[3]), p[4], stod(p[5]), stod(p[6]), stod(p[7]));
	        b.paid = (stoi(p[8]) == 1);
	        return b;
	    }
};

double applyDiscount(Bill &b, double pct) {
    if (pct < 0 || pct > 100) throw InputException("Discount must be 0-100");

    double discount = b.subtotal() * (pct / 100.0);

    b.roomCharge -= discount;
    cout<<"  Discount of Rs."<<fixed<<setprecision(2)<<discount<<" applied!"<<endl;
    return b.grandTotal();
}

//Staff Class (abstract base class)
class Staff{
	protected:
	    string staffID, name, role;
	    double salary;
	    string password;
	public:
	    Staff(const string &id, const string &n, const string &r, double s, const string &pwd) : staffID(id), name(n), role(r), salary(s), password(pwd) {}
	    virtual ~Staff() {}
	
	    virtual void showPermissions() const = 0;
	
	    string getStaffID() const{ return staffID; }
	    string getName() const{ return name; }
	    string getRole() const{ return role; }
	
	    bool authenticate(const string &pwd) const{ return pwd == password; }
	
	    void display() const{
	        cout<<left<< "ID:"<<setw(6)<<staffID<<" Name:"<<setw(18)<<name<<" Role:"<<setw(14)<<role<<" Rs."<<fixed<<setprecision(0)<<salary<<endl;
	    }
};

class Admin : public Staff{
	public:
	    Admin(const string &id, const string &n, const string &pwd) : Staff(id, n, "Admin", 80000, pwd) {}
	    void showPermissions() const override{
	        cout<<"  Permissions: Full access - rooms, guests, bookings, billing, staff, reports"<<endl;
	    }
};

class Receptionist : public Staff{
	public:
	    Receptionist(const string &id, const string &n, const string &pwd) : Staff(id, n, "Receptionist", 45000, pwd) {}
	    void showPermissions() const override{
	        cout<<"  Permissions: Check-in, check-out, billing, guest management"<<endl;
	    }
};

class Housekeeping : public Staff{
	public:
	    Housekeeping(const string &id, const string &n, const string &pwd) : Staff(id, n, "Housekeeping", 30000, pwd) {}
	    void showPermissions() const override {
	        cout<<"  Permissions: View occupied rooms and occupancy report"<<endl;
	    }
};

//Hotel Class - owns all data + lookups + file I/O
class Hotel {
    Room *rooms[MAX_ROOMS];
    Guest guests[MAX_GUESTS];
    Booking bookings[MAX_BOOKINGS];
    Bill bills[MAX_BILLS];
    Staff *staff[MAX_STAFF];

    int roomCount, guestCount, bookingCount, billCount, staffCount;
    int guestCounter, bookingCounter, billCounter;

    Stack<string, LOG_CAP> actionLog;

	public:
	    Staff *currentUser;
	
	    Hotel() : roomCount(0), guestCount(0), bookingCount(0), billCount(0), staffCount(0), guestCounter(100), bookingCounter(200), billCounter(300), currentUser(nullptr) 
		{
	        //Setup rooms
	        rooms[0] = new StandardRoom(101, 1);
	        rooms[1] = new StandardRoom(102, 1);
	        rooms[2] = new StandardRoom(103, 1);
	        rooms[3] = new StandardRoom(104, 1);
	        rooms[4] = new StandardRoom(105, 1);
	        rooms[5] = new DeluxeRoom(201, 2);
	        rooms[6] = new DeluxeRoom(202, 2);
	        rooms[7] = new DeluxeRoom(203, 2);
	        rooms[8] = new DeluxeRoom(204, 2);
	        rooms[9] = new SuiteRoom(301, 3);
	        rooms[10] = new SuiteRoom(302, 3);
	        roomCount = 11;
	
	        //Setup staff
	        staff[0] = new Admin("S001", "Umar Hussain", "admin123");
	        staff[1] = new Receptionist("S002", "Abdul Qadir", "recep123");
	        staff[2] = new Receptionist("S003", "Roshaan Agha", "recep1234");
	        staff[3] = new Housekeeping("S004", "Usman Mustafa", "house123");
	        staffCount = 4;
	        
	        //Load saved data from files
	        loadAll();
	    }
	
	    ~Hotel() {
	        for (int i=0; i<roomCount;  i++) delete rooms[i];
	        for (int i=0; i<staffCount; i++) delete staff[i];
	    }
	
	    //Lookups
	    Room *findRoom(int num) {
	        for (int i=0; i<roomCount; i++) {
	        	if (rooms[i]->getRoomNumber() == num) return rooms[i];
			}
	        return nullptr;
	    }
	    Guest *findGuest(const string &id) {
	        for (int i=0; i<guestCount; i++){
	        	if (guests[i].getGuestID() == id) return &guests[i];
			}           
	        return nullptr;
	    }
	
	    Booking *findBooking(const string &id) {
	        for (int i=0; i<bookingCount; i++) {
	        	if (bookings[i].getBookingID() == id) return &bookings[i];
			}
	        return nullptr;
	    }
	
	    Bill *findBillByBooking(const string &bookingID) {
	        for (int i=0; i<billCount; i++) {
	        	if (bills[i].getBookingID() == bookingID) return &bills[i];
			}
	        return nullptr;
	    }
	
	    //ID generators
	    string nextGuestID() { return "G" + to_string(++guestCounter); }
	    string nextBookingID() { return "B" + to_string(++bookingCounter); }
	    string nextBillID() { return "INV" + to_string(++billCounter); }
	
	    //Action log
	    void logAction(const string &action) { actionLog.push(action); }
	
	    //File I/O
	    void saveGuests() {
	        ofstream f("guests.txt");
	        if (!f) throw HotelException("Cannot open guests.txt for writing!");
	        for (int i=0; i<guestCount; i++) {
	        	f<<guests[i].serialize()<<endl;
			}
	    }
	
	    void saveBookings() {
	        ofstream f("bookings.txt");
	        if (!f) throw HotelException("Cannot open bookings.txt for writing!");
	        for (int i=0; i<bookingCount; i++) {
	        	f<<bookings[i].serialize()<<endl;
			}
	    }
	
	    void saveBills() {
	        ofstream f("billing.txt");
	        if (!f) throw HotelException("Cannot open billing.txt for writing!");
	        for (int i=0; i<billCount; i++) {
	        	f<<bills[i].serialize()<<endl;
			}
	    }
	
	    void loadAll() {

	        string line;
	        ifstream gf("guests.txt");
	        while (getline(gf, line) && guestCount < MAX_GUESTS) {
	        	try { if (!line.empty()) guests[guestCount++] = Guest::deserialize(line); } catch (...) {}
			}
	            
	        ifstream bf("bookings.txt");
	        while (getline(bf, line) && bookingCount < MAX_BOOKINGS) {
	        	 try { if (!line.empty()) bookings[bookingCount++] = Booking::deserialize(line); } catch (...) {}
			}
	           
	        ifstream billf("billing.txt");
	        while (getline(billf, line) && billCount < MAX_BILLS) {
	        	try { if (!line.empty()) bills[billCount++] = Bill::deserialize(line); } catch (...) {}
			}
	            
	        // Sync ID counters to highest existing IDs to prevent duplicates on reload
	        for (int i = 0; i < guestCount; i++) {
	            const string &gid = guests[i].getGuestID();
	            if (gid.size() > 1 && gid[0] == 'G') {
	                try { int n = stoi(gid.substr(1)); if (n > guestCounter) guestCounter = n; } catch (...) {}
	            }
	        }
	        for (int i = 0; i < bookingCount; i++) {
	            const string &bid = bookings[i].getBookingID();
	            if (bid.size() > 1 && bid[0] == 'B') {
	                try { int n = stoi(bid.substr(1)); if (n > bookingCounter) bookingCounter = n; } catch (...) {}
	            }
	        }
	        for (int i = 0; i < billCount; i++) {
	            const string &inv = bills[i].getBillID();
	            if (inv.size() > 3 && inv.substr(0, 3) == "INV") {
	                try { int n = stoi(inv.substr(3)); if (n > billCounter) billCounter = n; } catch (...) {}
	            }
	        }

	        // Restore room availability from active bookings
	        for (int i=0; i<bookingCount; i++) {
	            if (bookings[i].isActive() == 1) {
	                Room *r = findRoom(bookings[i].getRoomNumber());
	                if (r != nullptr) { r->setAvailable(false); }
	            }
	        }
	    }
	
	    //Login
	    bool login() {
	        UI::printHeader("STAFF LOGIN");
	        cout<<"  Staff ID : ";
	        string id;
	        getline(cin, id);
	        cout<<"  Password : ";
	        string pwd;
	        getline(cin, pwd);
	        for (int i=0; i<staffCount; i++) {
	            if (staff[i]->getStaffID() == id) {
	                if (!staff[i]->authenticate(pwd)) throw AuthException();
	                currentUser = staff[i];
	                logAction("LOGIN: " + currentUser->getName());
	                return true;
	            }
	        }
	        throw NotFoundException(id);
	    }
	
	    //Generate bill on checkout
	    void generateBill(const Booking &bk) {
	        Room *r = findRoom(bk.getRoomNumber());
	        Guest *g = findGuest(bk.getGuestID());
	        if (!r || !g) throw HotelException("Missing room or guest data for billing.");
	        if (billCount >= MAX_BILLS) throw HotelException("Bill storage is full.");

	        double rc = r->getPricePerNight() * bk.nights();
	        double ec = r->getExtraCharge() * bk.nights();
	        double sc = bk.getServiceTotal();
	        bills[billCount++] = Bill(nextBillID(), bk.getBookingID(), g->getName(), bk.getRoomNumber(), r->getRoomType(), rc, sc, ec);
	        saveBills();
	        cout<<endl<<"  Bill generated:"<<endl;
	        bills[billCount - 1].display();
	    }
	
	    //Expose arrays to main for direct use
	    Room **getRooms() { return rooms; }
	    Guest *getGuests() { return guests; }
	    Booking *getBookings() { return bookings; }
	    Bill *getBills() { return bills; }
	    Staff **getStaff() { return staff; }
	
	    int getRoomCount() const{ return roomCount; }
	    int getGuestCount() const{ return guestCount; }
	    int getBookingCount() const{ return bookingCount; }
	    int getBillCount() const{ return billCount; }
	    int getStaffCount() const{ return staffCount; }
	
	    void incrementGuestCount() { guestCount++; }
	    void incrementBookingCount() { bookingCount++; }
	    void incrementBillCount() { billCount++; }
	
	    Stack<string, LOG_CAP>& getLog() { return actionLog; }
};

//MAIN  -  all menus and program logic live here
int main() {
    Hotel hotel;
    UI::printHeader("SUNSET HOTEL - KARACHI");
    cout<<"  \tWelcome to the Hotel Management System"<<endl;
    UI::printLine();

    //LOGIN
    bool loggedIn = false;
    int attempts = 0;
    while (!loggedIn && attempts < 3) {
        try {
            loggedIn = hotel.login();
        }
        catch (HotelException& e) {
            attempts++;
            cout<<"  [ERROR] "<<e.what()<<" (" << (3 - attempts)<<" attempts remaining)"<<endl;
        }
    }
    if (!loggedIn) {
        cout<<"  Too many failed attempts. Exiting."<<endl;
        return 1;
    }

    cout<<endl<<"  Welcome, "<<hotel.currentUser->getName()<<" ["<<hotel.currentUser->getRole()<<"]"<<endl;
    hotel.currentUser->showPermissions();
    cout<<endl;

    //MAIN MENU
    int choice;
    do{
        UI::printHeader("MAIN MENU");
        cout<<"  Logged in as: "<<hotel.currentUser->getName()<<" ["<< hotel.currentUser->getRole()<<"]"<<endl;
        UI::printLine('-');
        cout<<"  1. Room Management"<<endl;
        cout<<"  2. Guest Management"<<endl;
        cout<<"  3. Booking / Check-In / Check-Out"<<endl;
        cout<<"  4. Billing"<<endl;
        cout<<"  5. Staff Management"<<endl;
        cout<<"  6. Reports"<<endl;
        cout<<"  0. Logout"<<endl;
        UI::printLine('-');

        try {
            choice = UI::readInt("  Choice: ");
        }
        catch (HotelException &e) { cout<<"  [ERROR] "<<e.what()<<endl; choice = -1; }

        // 1. ROOM MANAGEMENT
        if (choice == 1) {
            int rc;
            do{
                UI::printHeader("ROOM MANAGEMENT");
                cout<<"  1. View All Rooms"<<endl;
                cout<<"  2. View Available Rooms"<<endl;
                cout<<"  3. Search by Type"<<endl;
                cout<<"  4. Search by Max Price"<<endl;
                cout<<"  5. Update Price (Admin)"<<endl;
                cout<<"  0. Back"<<endl;
                try{
                    rc = UI::readInt("  Choice: ");

                    if (rc == 1) {
                        UI::printHeader("ALL ROOMS");
                        printPtrArray(hotel.getRooms(), hotel.getRoomCount());
                    }
                    else if (rc == 2) {
                        UI::printHeader("AVAILABLE ROOMS");
                        bool found = false;
                        for (int i=0; i<hotel.getRoomCount(); i++) {
                            if (hotel.getRooms()[i]->isAvailable()) {
                                hotel.getRooms()[i]->display();
                                found = true;
                            }
                        }
                        if (!found) cout<<"  No rooms currently available!"<<endl;
                    }
                    else if (rc == 3) {
                        string t = UI::readStr("  Type (Standard/Deluxe/Suite): ");
                        bool found = false;
                        for (int i=0; i<hotel.getRoomCount(); i++) {
                            if (hotel.getRooms()[i]->getRoomType() == t) {
                                hotel.getRooms()[i]->display();
                                found = true;
                            }
                        }
                        if (!found) cout<<"  No rooms of that type found!"<<endl;
                    }
                    else if (rc == 4) {
                        double maxP = UI::readDouble("  Max price (Rs.): ");
                        bool found = false;
                        for (int i=0; i<hotel.getRoomCount(); i++) {
                            if (hotel.getRooms()[i]->getPricePerNight() <= maxP) {
                                hotel.getRooms()[i]->display();
                                found = true;
                            }
                        }
                        if (!found) cout<<"  No rooms within that budget!"<<endl;
                    }
                    else if (rc == 5) {
                        if (hotel.currentUser->getRole() != "Admin") {
                            cout<<"  Access denied. Admins only."<<endl;
                        }
                        else {
                            int rn = UI::readInt("  Room number: ");
                            double np = UI::readDouble("  New price: ");
                            Room *r = hotel.findRoom(rn);
                            if (!r) throw NotFoundException("Room " + to_string(rn));
                            r->setPrice(np);
                            cout<<"  Price updated!"<<endl;
                            hotel.logAction("PRICE UPDATE: Room " + to_string(rn));
                        }
                    }
                    else if (rc != 0) {
                        cout<<"  Invalid choice! Please enter a number from the menu."<<endl;
                    }
                }
                catch (HotelException &e) { cout<<"  [ERROR] "<<e.what()<<endl; }
            } while (rc != 0);
        }

        //2. GUEST MANAGEMENT
        else if (choice == 2) {
            int gc;
            do {
                UI::printHeader("GUEST MANAGEMENT");
                cout<<"  1. Register New Guest"<<endl;
                cout<<"  2. View All Guests"<<endl;
                cout<<"  3. Search Guest by ID"<<endl;
                cout<<"  0. Back"<<endl;
                try{
                    gc = UI::readInt("  Choice: ");

                    if (gc == 1) {
                        if (hotel.getGuestCount() >= MAX_GUESTS) throw HotelException("Guest list is full.");
                        string n = UI::readStr("  Full Name : ");
                        string c = UI::readStr("  CNIC      : ");
                        string p = UI::readStr("  Phone     : ");
                        string id = hotel.nextGuestID();
                        hotel.getGuests()[hotel.getGuestCount()] = Guest(id, n, c, p);
                        hotel.incrementGuestCount();
                        hotel.saveGuests();
                        cout<<"  Guest registered. ID: "<<id<<endl;
                        hotel.logAction("GUEST REGISTERED: " + id);
                    }
                    else if (gc == 2) {
                        UI::printHeader("ALL GUESTS");
                        printArray(hotel.getGuests(), hotel.getGuestCount());
                    }
                    else if (gc == 3) {
                        string id = UI::readStr("  Guest ID: ");
                        Guest *g = hotel.findGuest(id);
                        if (!g) throw NotFoundException(id);
                        g->display();
                    }
                    else if (gc != 0) {
                        cout<<"  Invalid choice! Please enter a number from the menu."<<endl;
                    }
                }
                catch (HotelException& e) { cout<<"  [ERROR] "<<e.what()<<endl; }
            } while (gc != 0);
        }

        // 3. BOOKING / CHECK-IN / CHECK-OUT
        else if (choice == 3) {
            int bc;
            do {
                UI::printHeader("BOOKING MANAGEMENT");
                cout<<"  1. New Booking (Check-In)"<<endl;
                cout<<"  2. Check-Out"<<endl;
                cout<<"  3. View All Bookings"<<endl;
                cout<<"  4. View Active Bookings"<<endl;
                cout<<"  5. Add Service to Booking"<<endl;
                cout<<"  0. Back"<<endl;
                try {
                    bc = UI::readInt("  Choice: ");

                    if (bc == 1) {
                        if (hotel.getBookingCount() >= MAX_BOOKINGS) throw HotelException("Booking list is full.");
                        string gid = UI::readStr("  Guest ID : ");
                        if (!hotel.findGuest(gid)) throw NotFoundException(gid);
                        int rn = UI::readInt("  Room No  : ");
                        Room *r = hotel.findRoom(rn);
                        if (!r) throw NotFoundException("Room " + to_string(rn));
                        if (!r->isAvailable()) throw RoomUnavailableEx(rn);
                        Date ci = Date::readDate("  Check-In ");
                        Date co = Date::readDate("  Check-Out");
                        string bid = hotel.nextBookingID();
                        hotel.getBookings()[hotel.getBookingCount()] = Booking(bid, gid, rn, ci, co);
                        hotel.incrementBookingCount();
                        r->setAvailable(false);
                        hotel.findGuest(gid)->addStay();
                        hotel.saveGuests();
                        hotel.saveBookings();
                        cout<<"  Booking confirmed. ID: "<<bid<<endl;
                        hotel.logAction("BOOKING: " + bid);
                    }
                    else if (bc == 2) {
                        string bid = UI::readStr("  Booking ID: ");
                        Booking *bk = hotel.findBooking(bid);
                        if (!bk) throw NotFoundException(bid);
                        if (!bk->isActive()) {
                            cout<<"  Booking is already closed!"<<endl;
                        }
                        else {
                            Room *r = hotel.findRoom(bk->getRoomNumber());
                            if (r) r->setAvailable(true);
                            bk->close();
                            hotel.generateBill(*bk);
                            hotel.saveBookings();
                            hotel.logAction("CHECKOUT: " + bid);
                        }
                    }
                    else if (bc == 3) {
                        UI::printHeader("ALL BOOKINGS");
                        printArray(hotel.getBookings(), hotel.getBookingCount());
                    }
                    else if (bc == 4) {
                        UI::printHeader("ACTIVE BOOKINGS");
                        bool found = false;
                        for (int i = 0; i < hotel.getBookingCount(); i++) {
                            if (hotel.getBookings()[i].isActive()) {
                                hotel.getBookings()[i].display();
                                found = true;
                            }
                        }
                        if (!found) cout<<"  No active bookings!"<<endl;
                    }
                    else if (bc == 5) {
                        string bid = UI::readStr("  Booking ID: ");
                        Booking *bk = hotel.findBooking(bid);
                        if (!bk) throw NotFoundException(bid);
                        if (!bk->isActive()) throw HotelException("Booking is already closed.");
                        cout<<"  1. Room Service  (Rs.500)"<<endl;
                        cout<<"  2. Laundry       (Rs.300)"<<endl;
                        cout<<"  3. Dining        (Rs.800)"<<endl;
                        cout<<"  4. Spa           (Rs.2000)"<<endl;
                        int s = UI::readInt("  Choice: ");
                        Service svc;
                        if (s == 1) svc = Service("Room Service", 500);
                        else if (s == 2) svc = Service("Laundry", 300);
                        else if (s == 3) svc = Service("Dining", 800);
                        else if (s == 4) svc = Service("Spa", 2000);
                        else throw InputException("Service choice");
                        bk->addService(svc);
                        hotel.saveBookings();
                        cout<<"  Service added!"<<endl;
                    }
                    else if (bc != 0) {
                        cout<<"  Invalid choice! Please enter a number from the menu."<<endl;
                    }
                }
                catch (HotelException &e) { cout<<"  [ERROR] "<<e.what()<<endl; }
            } while (bc != 0);
        }
 
        //  4. BILLING
        else if (choice == 4) {
            int blc;
            do {
                UI::printHeader("BILLING");
                cout<<"  1. View Bill by Booking ID"<<endl;
                cout<<"  2. Mark Bill as Paid"<<endl;
                cout<<"  3. Apply Discount (Admin)"<<endl;
                cout<<"  4. View All Bills"<<endl;
                cout<<"  5. Revenue Summary"<<endl;
                cout<<"  0. Back"<<endl;
                try {
                    blc = UI::readInt("  Choice: ");

                    if (blc == 1) {
                        string bid = UI::readStr("  Booking ID: ");
                        Bill* b = hotel.findBillByBooking(bid);
                        if (!b) throw NotFoundException(bid);
                        b->display();
                    }
                    else if (blc == 2) {
                        string bid = UI::readStr("  Booking ID: ");
                        Bill* b = hotel.findBillByBooking(bid);
                        if (!b) throw NotFoundException(bid);
                        if (b->isPaid()) {
                            cout<<"  Bill is already paid!"<<endl;
                        }
                        else {
                            b->markPaid();
                            hotel.saveBills();
                            cout<<"  Payment recorded. Thank you!"<<endl;
                            hotel.logAction("PAID: " + b->getBillID());
                        }
                    }
                    else if (blc == 3) {
                        if (hotel.currentUser->getRole() != "Admin") {
                            cout<<"  Access denied. Admins only!"<<endl;
                        }
                        else {
                            string bid = UI::readStr("  Booking ID: ");
                            Bill* b = hotel.findBillByBooking(bid);
                            if (!b) throw NotFoundException(bid);
                            double pct = UI::readDouble("  Discount %: ");
                            double newTotal = applyDiscount(*b, pct);  // friend function
                            cout<<"  New grand total: Rs."<<fixed<<setprecision(2)<<newTotal<<endl;
                            hotel.saveBills();
                        }
                    }
                    else if (blc == 4) {
                        UI::printHeader("ALL BILLS");
                        printArray(hotel.getBills(), hotel.getBillCount());
                    }
                    else if (blc == 5) {
                        double total = 0, collected = 0;
                        int paidCount = 0, unpaidCount = 0;
                        for (int i=0; i<hotel.getBillCount(); i++) {
                            total += hotel.getBills()[i].grandTotal();
                            if (hotel.getBills()[i].isPaid()) {
                                collected += hotel.getBills()[i].grandTotal();
                                paidCount++;
                            }
                            else unpaidCount++;
                        }
                        UI::printHeader("REVENUE SUMMARY");
                        cout<<fixed<<setprecision(2);
                        cout<<"  Total Bills   : "<<hotel.getBillCount() <<endl;
                        cout<<"  Paid          : "<<paidCount<<endl;
                        cout<<"  Unpaid        : "<<unpaidCount<<endl;
                        cout<<"  Collected     : Rs."<<collected<<endl;
                        cout<<"  Pending       : Rs."<<(total - collected)<<endl;
                        cout<<"  Total Revenue : Rs."<<total<<endl;
                    }
                    else if (blc != 0) {
                        cout<<"  Invalid choice! Please enter a number from the menu."<<endl;
                    }
                }
                catch (HotelException &e) { cout <<"  [ERROR] "<<e.what()<<endl; }
            } while (blc != 0);
        }

        //5. STAFF MANAGEMENT
        else if (choice == 5) {
            if (hotel.currentUser->getRole() != "Admin") {
                cout<<"  Access denied. Admins only!"<<endl;
            }
            else {
                int sc;
                do {
                    UI::printHeader("STAFF MANAGEMENT");
                    cout<<"  1. View All Staff"<<endl;
                    cout<<"  2. Role Permissions"<<endl;
                    cout<<"  0. Back"<<endl;
                    try {
                        sc = UI::readInt("  Choice: ");
                        if (sc == 1) {
                            UI::printHeader("ALL STAFF");
                            printPtrArray(hotel.getStaff(), hotel.getStaffCount());
                        }
                        else if (sc == 2) {
                            UI::printHeader("ROLE PERMISSIONS");
                            for (int i=0; i<hotel.getStaffCount(); i++) {
                                cout<<endl<<"  "<<hotel.getStaff()[i]->getName()<<" ("<<hotel.getStaff()[i]->getRole()<<"):"<<endl;
                                hotel.getStaff()[i]->showPermissions();  // polymorphism
                            }
                        }
                        else if (sc != 0) {
                            cout<<"  Invalid choice! Please enter a number from the menu."<<endl;
                        }
                    }
                    catch (HotelException &e) { cout<<"  [ERROR] "<<e.what()<<endl; }
                } while (sc != 0);
            }
        }

        //6. REPORTS
        else if (choice == 6) {
            int rpc;
            do {
                UI::printHeader("REPORTS");
                cout<<"  1. Occupancy Report"<<endl;
                cout<<"  2. Action Log"<<endl;
                cout<<"  0. Back"<<endl;
                rpc = UI::readInt("  Choice: ");

                if (rpc == 1) {
                    int occupied = 0;
                    for (int i=0; i<hotel.getRoomCount(); i++)
                        if (!hotel.getRooms()[i]->isAvailable()) occupied++;
                    double rate = (hotel.getRoomCount() > 0) ? (occupied * 100.0 / hotel.getRoomCount()) : 0;
                    UI::printHeader("OCCUPANCY REPORT");
                    cout<<"  Total Rooms : "<<hotel.getRoomCount()<<endl;
                    cout<<"  Occupied    : "<<occupied<<endl;
                    cout<<"  Available   : "<<(hotel.getRoomCount()-occupied)<<endl;
                    cout<<"  Rate        : "<<fixed<<setprecision(1)<<rate<< "%"<<endl;
                }
                else if (rpc == 2) {
                    UI::printHeader("ACTION LOG");
                    if (hotel.getLog().isEmpty()) {
                        cout<<"  No actions logged yet!"<<endl;
                    }
                    else {
                        for (int i=0; i<hotel.getLog().size(); i++)
                            cout<<"  >> "<<hotel.getLog().get(i)<<endl;
                    }
                }
                else if (rpc != 0) {
                    cout<<"  Invalid choice! Please enter a number from the menu."<<endl;
                }
            } while (rpc != 0);
        }

        //  0. LOGOUT
        else if (choice == 0) {
            hotel.logAction("LOGOUT: " + hotel.currentUser->getName());
            cout<<"  Goodbye, "<<hotel.currentUser->getName()<<"!"<<endl;
        }
        else {
            cout<<"  Invalid choice! Please enter a number from the menu."<<endl;
        }
    } while (choice != 0);
    return 0;
}
