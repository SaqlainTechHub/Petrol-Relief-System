// Petrol Relief Management System - Data Structures ka project
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

// Scheme ke rules (yahan se change kar sakte hain)
const string ADMIN_PASSWORD = "admin123";
const int RELIEF_PER_LITRE = 100;
const int BIKE_QUOTA = 20, CAR_QUOTA = 30; // mahine ke litres
const int BIKE_TOKEN = 5, CAR_TOKEN = 10;  // aik token ke litres

// Singly linked list: har user ki token history
struct History
{
    int litres;
    int pumpId;
    History *next;
};

struct User
{
    string cnic, name;
    int type;        // 1 = bike/rickshaw, 2 = car
    int remaining;   // is mahine ke baqi litres
    int tokenLitres; // 0 matlab koi token nahi
    History *history;
    bool urgent; // rickshaw ko pehle approve karte hain
};

void addHistory(User *u, int litres, int pumpId)
{
    History *n = new History;
    n->litres = litres;
    n->pumpId = pumpId;
    n->next = NULL;

    if (u->history == NULL)
    {
        u->history = n;
        return;
    }
    History *t = u->history;
    while (t->next != NULL)
        t = t->next;
    t->next = n;
}

void removeLastHistory(User *u)
{
    if (u->history == NULL)
        return;
    if (u->history->next == NULL)
    {
        delete u->history;
        u->history = NULL;
        return;
    }
    History *t = u->history;
    while (t->next->next != NULL)
        t = t->next;
    delete t->next;
    t->next = NULL;
}

// Queue: applications jo approval ka wait kar rahi hain
struct QNode
{
    User *user;
    QNode *next;
};
QNode *frontQ = NULL, *rearQ = NULL;

// Priority queue: urgent wale normal walon se aage, apni tarteeb mein
void enqueue(User *u)
{
    QNode *n = new QNode;
    n->user = u;
    n->next = NULL;
    if (frontQ == NULL)
    {
        frontQ = rearQ = n;
    }
    else if (u->urgent && !frontQ->user->urgent)
    {
        n->next = frontQ;
        frontQ = n;
    }
    else if (u->urgent)
    {
        QNode *t = frontQ;
        while (t->next != NULL && t->next->user->urgent)
        {
            t = t->next;
        }
        n->next = t->next;
        t->next = n;
        if (n->next == NULL)
        {
            rearQ = n;
        }
    }
    else
    {
        rearQ->next = n;
        rearQ = n;
    }
}

User *dequeue()
{
    if (frontQ == NULL)
        return NULL;
    QNode *t = frontQ;
    User *u = t->user;
    frontQ = frontQ->next;
    if (frontQ == NULL)
        rearQ = NULL;
    delete t;
    return u;
}

bool inQueue(string cnic)
{
    for (QNode *t = frontQ; t != NULL; t = t->next)
        if (t->user->cnic == cnic)
            return true;
    return false;
}

// Doubly linked list: pump ki saari transactions
struct Trans
{
    string cnic;
    int litres, pumpId;
    Trans *prev, *next;
};
Trans *head = NULL, *tail = NULL;

void addTrans(string cnic, int litres, int pumpId)
{
    Trans *n = new Trans;
    n->cnic = cnic;
    n->litres = litres;
    n->pumpId = pumpId;
    n->prev = tail;
    n->next = NULL;

    if (tail == NULL)
        head = tail = n;
    else
    {
        tail->next = n;
        tail = n;
    }
}

void removeLastTrans()
{
    if (tail == NULL)
        return;
    Trans *t = tail;
    tail = tail->prev;
    if (tail == NULL)
        head = NULL;
    else
        tail->next = NULL;
    delete t;
}

void showTrans(bool forward)
{
    Trans *t = tail;
    if (forward)
    {
        t = head;
    }
    if (t == NULL)
        cout << "No transactions yet.\n";
    while (t != NULL)
    {
        cout << t->cnic << " | " << t->litres << " L | pump " << t->pumpId << endl;
        if (forward)
        {
            t = t->next;
        }
        else
        {
            t = t->prev;
        }
    }
}

// Stack: aakhri redemption undo karne ke liye
struct SNode
{
    User *user;
    int litres;
    SNode *next;
};
SNode *top = NULL;

void push(User *u, int litres)
{
    SNode *n = new SNode;
    n->user = u;
    n->litres = litres;
    n->next = top;
    top = n;
}

void undo()
{
    if (top == NULL)
    {
        cout << "Nothing to undo.\n";
        return;
    }
    SNode *t = top;
    t->user->remaining += t->litres;
    t->user->tokenLitres = t->litres; // token dobara active ho jata hai
    removeLastHistory(t->user);
    removeLastTrans();
    cout << "Undone for " << t->user->name << endl;
    top = top->next;
    delete t;
}

// BST: petrol pump ko ID se search karte hain
struct Pump
{
    int id;
    string name;
    Pump *left, *right;
};

Pump *insertPump(Pump *root, int id, string name)
{
    if (root == NULL)
    {
        Pump *n = new Pump;
        n->id = id;
        n->name = name;
        n->left = NULL;
        n->right = NULL;
        return n;
    }
    if (id < root->id)
        root->left = insertPump(root->left, id, name);
    else if (id > root->id)
        root->right = insertPump(root->right, id, name);
    return root;
}

Pump *findPump(Pump *root, int id)
{
    if (root == NULL || root->id == id)
        return root;
    if (id < root->id)
        return findPump(root->left, id);
    return findPump(root->right, id);
}

int bstHeight(Pump *root)
{
    if (root == NULL)
        return 0;
    int l = bstHeight(root->left), r = bstHeight(root->right);
    if (l > r)
    {
        return l + 1;
    }
    return r + 1;
}

// AVL tree: approved users ko CNIC se search karte hain
struct AVL
{
    string cnic;
    User *user;
    int height;
    AVL *left, *right;
};

int height(AVL *n)
{
    if (n == NULL)
    {
        return 0;
    }
    return n->height;
}

void updateHeight(AVL *n)
{
    int l = height(n->left), r = height(n->right);
    if (l > r)
    {
        n->height = l + 1;
    }
    else
    {
        n->height = r + 1;
    }
}

AVL *rotateRight(AVL *y)
{
    AVL *x = y->left;
    y->left = x->right;
    x->right = y;
    updateHeight(y);
    updateHeight(x);
    return x;
}

AVL *rotateLeft(AVL *x)
{
    AVL *y = x->right;
    x->right = y->left;
    y->left = x;
    updateHeight(x);
    updateHeight(y);
    return y;
}

AVL *insertAVL(AVL *root, string cnic, User *u)
{
    if (root == NULL)
    {
        AVL *n = new AVL;
        n->cnic = cnic;
        n->user = u;
        n->height = 1;
        n->left = NULL;
        n->right = NULL;
        return n;
    }
    if (cnic < root->cnic)
        root->left = insertAVL(root->left, cnic, u);
    else if (cnic > root->cnic)
        root->right = insertAVL(root->right, cnic, u);
    else
        return root;

    updateHeight(root);
    int balance = height(root->left) - height(root->right);

    if (balance > 1)
    {                                // left side bhari hai
        if (cnic > root->left->cnic) // LR case
            root->left = rotateLeft(root->left);
        return rotateRight(root); // LL case
    }
    if (balance < -1)
    {                                 // right side bhari hai
        if (cnic < root->right->cnic) // RL case
            root->right = rotateRight(root->right);
        return rotateLeft(root); // RR case
    }
    return root;
}

User *findUser(AVL *root, string cnic)
{
    if (root == NULL)
        return NULL;
    if (cnic == root->cnic)
        return root->user;
    if (cnic < root->cnic)
        return findUser(root->left, cnic);
    return findUser(root->right, cnic);
}

AVL *users = NULL;
Pump *pumps = NULL;

// Input lene wale functions
string readText(string msg)
{
    string s;
    cout << msg;
    if (!getline(cin, s))
        exit(0);
    return s;
}

int readNumber(string msg)
{
    return atoi(readText(msg).c_str()); // ghalat input 0 ban jata hai
}

bool validCnic(string c)
{
    if (c.length() != 13)
        return false;
    for (int i = 0; i < 13; i++)
        if (c[i] < '0' || c[i] > '9')
            return false;
    return true;
}

User *askUser()
{
    User *u = findUser(users, readText("CNIC: "));
    if (u == NULL)
        cout << "No approved user with this CNIC.\n";
    return u;
}

// Menu ke functions
void registerUser()
{
    string cnic = readText("CNIC (13 digits, no dashes): ");
    if (!validCnic(cnic))
    {
        cout << "Invalid CNIC.\n";
        return;
    }
    if (findUser(users, cnic) != NULL || inQueue(cnic))
    {
        cout << "This CNIC has already applied.\n";
        return;
    }
    string name = readText("Name: ");
    int type = readNumber("1 = Bike/Rickshaw, 2 = Car: ");
    if (type != 1 && type != 2)
    {
        cout << "Invalid type.\n";
        return;
    }
    int year = readNumber("Vehicle registration year: ");
    if ((type == 1 && year < 2011) || (type == 2 && year < 2006))
    {
        cout << "Not eligible: vehicle too old or invalid year.\n";
        return;
    }
    if (type == 2)
    {
        int cc = readNumber("Engine cc: ");
        if (cc <= 0 || cc > 800)
        {
            cout << "Not eligible: car must be up to 800cc.\n";
            return;
        }
    }
    int quota = BIKE_QUOTA;
    if (type == 2)
    {
        quota = CAR_QUOTA;
    }
    User *u = new User;
    u->cnic = cnic;
    u->name = name;
    u->type = type;
    u->remaining = quota;
    u->tokenLitres = 0;
    u->history = NULL;
    u->urgent = false;
    if (type == 1)
    {
        u->urgent = (readText("Is it a rickshaw? (y/n): ") == "y");
    }
    enqueue(u);
    cout << "Application added to queue.\n";
}

void processApplication()
{
    User *u = dequeue();
    if (u == NULL)
    {
        cout << "Queue is empty.\n";
        return;
    }
    users = insertAVL(users, u->cnic, u);
    cout << "Approved: " << u->name << endl;
}

void showUser()
{
    User *u = askUser();
    if (u == NULL)
        return;
    cout << "Name: " << u->name << "\nRemaining: " << u->remaining
         << " L\nActive token: " << u->tokenLitres << " L\nHistory:\n";
    for (History *h = u->history; h != NULL; h = h->next)
        cout << "  " << h->litres << " L at pump " << h->pumpId << endl;
}

void generateToken()
{
    User *u = askUser();
    if (u == NULL)
        return;
    if (u->tokenLitres > 0)
    {
        cout << "Token already active.\n";
        return;
    }
    if (u->remaining == 0)
    {
        cout << "Monthly quota finished.\n";
        return;
    }
    int size = BIKE_TOKEN;
    if (u->type == 2)
    {
        size = CAR_TOKEN;
    }
    u->tokenLitres = size;
    if (u->remaining < size)
    {
        u->tokenLitres = u->remaining;
    }
    cout << "Token: " << u->tokenLitres << " L, relief Rs " << u->tokenLitres * RELIEF_PER_LITRE
         << endl;
}

void redeemToken()
{
    User *u = askUser();
    if (u == NULL)
        return;
    if (u->tokenLitres == 0)
    {
        cout << "No active token.\n";
        return;
    }
    int id = readNumber("Pump ID (10, 20, 30): ");
    Pump *p = findPump(pumps, id);
    if (p == NULL)
    {
        cout << "Pump not found.\n";
        return;
    }
    int litres = u->tokenLitres;
    u->remaining -= litres;
    u->tokenLitres = 0;
    addHistory(u, litres, id);
    addTrans(u->cnic, litres, id);
    push(u, litres);
    cout << "Redeemed at " << p->name << ". Saved Rs " << litres * RELIEF_PER_LITRE << endl;
}

void compareTrees()
{
    Pump *b = NULL;
    AVL *a = NULL;
    for (int i = 1001; i <= 1100; i++)
    { // 100 keys tarteeb se insert
        b = insertPump(b, i, "test");
        a = insertAVL(a, to_string(i), NULL);
    }
    cout << "BST height: " << bstHeight(b) << "\nAVL height: " << height(a) << endl;
}

// Height update karo aur zarurat ho to rotate karo (delete ke baad)
AVL *rebalance(AVL *root)
{
    updateHeight(root);
    int balance = height(root->left) - height(root->right);
    if (balance > 1)
    {
        if (height(root->left->left) < height(root->left->right))
        {
            root->left = rotateLeft(root->left);
        }
        return rotateRight(root);
    }
    if (balance < -1)
    {
        if (height(root->right->right) < height(root->right->left))
        {
            root->right = rotateRight(root->right);
        }
        return rotateLeft(root);
    }
    return root;
}

AVL *deleteAVL(AVL *root, string cnic)
{
    if (root == NULL)
    {
        return NULL;
    }
    if (cnic < root->cnic)
    {
        root->left = deleteAVL(root->left, cnic);
    }
    else if (cnic > root->cnic)
    {
        root->right = deleteAVL(root->right, cnic);
    }
    else if (root->left == NULL || root->right == NULL)
    {
        AVL *child = root->left;
        if (child == NULL)
        {
            child = root->right;
        }
        delete root;
        return child;
    }
    else
    {
        // do bachay hain: right side ka sab se chhota node upar lao
        AVL *small = root->right;
        while (small->left != NULL)
        {
            small = small->left;
        }
        root->cnic = small->cnic;
        root->user = small->user;
        root->right = deleteAVL(root->right, small->cnic);
    }
    return rebalance(root);
}

void deleteUser()
{
    if (readText("Admin password: ") != ADMIN_PASSWORD)
    {
        cout << "Wrong password.\n";
        return;
    }
    User *u = askUser();
    if (u == NULL)
    {
        return;
    }
    // undo stack khali karo taake deleted user wapas use na ho
    while (top != NULL)
    {
        SNode *t = top;
        top = top->next;
        delete t;
    }
    users = deleteAVL(users, u->cnic);
    cout << "User deleted.\n";
}

// Inorder traversal: users CNIC ki tarteeb mein
void showAllUsers(AVL *root)
{
    if (root == NULL)
    {
        return;
    }
    showAllUsers(root->left);
    cout << root->cnic << " | " << root->user->name << " | " << root->user->remaining << " L left\n";
    showAllUsers(root->right);
}

void showQueue()
{
    if (frontQ == NULL)
    {
        cout << "Queue is empty.\n";
    }
    for (QNode *t = frontQ; t != NULL; t = t->next)
    {
        cout << t->user->cnic << " | " << t->user->name << endl;
    }
}

// ---------- File handling ----------
// status: 1 = approved, 0 = queue mein
void writeUser(ofstream &file, User *u, int status)
{
    file << "U " << status << " " << u->cnic << " " << u->type << " " << u->remaining << " " << u->tokenLitres
         << "\n"
         << u->name << "\n";
}

void writeTree(ofstream &file, AVL *root)
{
    if (root == NULL)
    {
        return;
    }
    writeUser(file, root->user, 1);
    writeTree(file, root->left);
    writeTree(file, root->right);
}

void saveData()
{
    ofstream file("data.txt");
    writeTree(file, users);
    for (QNode *t = frontQ; t != NULL; t = t->next)
    {
        int status = 0;
        if (t->user->urgent)
        {
            status = 2;
        }
        writeUser(file, t->user, status);
    }
    for (Trans *t = head; t != NULL; t = t->next)
    {
        file << "T " << t->cnic << " " << t->litres << " " << t->pumpId << "\n";
    }
}

void loadData()
{
    ifstream file("data.txt");
    string tag;
    while (file >> tag)
    {
        if (tag == "U")
        {
            int status;
            User *u = new User;
            file >> status >> u->cnic >> u->type >> u->remaining >> u->tokenLitres;
            file.ignore();
            getline(file, u->name);
            u->history = NULL;
            u->urgent = (status == 2);
            if (status == 1)
            {
                users = insertAVL(users, u->cnic, u);
            }
            else
            {
                enqueue(u);
            }
        }
        else
        {
            string cnic;
            int litres, pumpId;
            file >> cnic >> litres >> pumpId;
            addTrans(cnic, litres, pumpId);
            User *u = findUser(users, cnic);
            if (u != NULL)
            {
                addHistory(u, litres, pumpId);
            }
        }
    }
}

// ---------- Dashboard ----------
int countUsers(AVL *root)
{
    if (root == NULL)
    {
        return 0;
    }
    return 1 + countUsers(root->left) + countUsers(root->right);
}

void showDashboard()
{
    int total = 0;
    int count10 = 0, count20 = 0, count30 = 0;
    for (Trans *t = head; t != NULL; t = t->next)
    {
        total = total + t->litres;
        if (t->pumpId == 10)
        {
            count10++;
        }
        else if (t->pumpId == 20)
        {
            count20++;
        }
        else
        {
            count30++;
        }
    }
    cout << "Approved users: " << countUsers(users) << endl;
    cout << "Litres given: " << total << endl;
    cout << "Total relief: Rs " << total * RELIEF_PER_LITRE << endl;
    cout << "Transactions at pump 10: " << count10 << ", pump 20: " << count20 << ", pump 30: " << count30 << endl;
}

int main()
{
    pumps = insertPump(pumps, 20, "PSO Blue Area");
    pumps = insertPump(pumps, 10, "Shell F-10");
    pumps = insertPump(pumps, 30, "Total G-9");

    loadData();

    int choice;
    do
    {
        cout << "\n===== PETROL RELIEF SYSTEM =====\n"
             << "1. Register applicant\n2. Process next application\n"
             << "3. Search user and history\n4. Generate token\n5. Redeem token\n"
             << "6. Transactions (oldest first)\n7. Transactions (newest first)\n"
             << "8. Undo last redemption\n9. Compare BST and AVL\n"
             << "10. Show queue\n11. Show all users\n12. Delete user (admin)\n13. Summary dashboard\n0. Save and exit\n";
        choice = readNumber("Choice: ");
        switch (choice)
        {
        case 1:
            registerUser();
            break;
        case 2:
            processApplication();
            break;
        case 3:
            showUser();
            break;
        case 4:
            generateToken();
            break;
        case 5:
            redeemToken();
            break;
        case 6:
            showTrans(true);
            break;
        case 7:
            showTrans(false);
            break;
        case 8:
            undo();
            break;
        case 9:
            compareTrees();
            break;
        case 10:
            showQueue();
            break;
        case 11:
            showAllUsers(users);
            break;
        case 12:
            deleteUser();
            break;
        case 13:
            showDashboard();
            break;
        case 0:
            cout << "Goodbye!\n";
            break;
        default:
            cout << "Invalid choice.\n";
        }
        saveData(); // har kaam ke baad save
    } while (choice != 0);
    return 0;
}