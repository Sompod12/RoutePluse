#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#define MAX_LEN 50
#define MAX_TRIPS 100
#define MAX_BOOKINGS 1000
#define MAX_USERS 100

#define USER_FILE "users.txt"
#define TRIP_FILE "trips.txt"
#define BOOKING_FILE "bookings.txt"
#define PAYMENT_FILE "payments.txt"
#define RATING_FILE "ratings.txt"
#define FEEDBACK_FILE "feedback.txt"
#define TICKET_FILE "ticket.txt"
#define VERIFY_FILE "verifications.txt"

typedef struct
{
    char username[MAX_LEN];
    char password[MAX_LEN];
    char role[MAX_LEN];
} User;

typedef struct
{
    int trip_id;
    char origin[MAX_LEN];
    char destination[MAX_LEN];
    char date[MAX_LEN];
    char time[MAX_LEN];
    int available_seats;
    float base_fare;
} Trip;

typedef struct
{
    int booking_id;
    char username[MAX_LEN];
    int trip_id;
    int seat_number;
    float final_fare;
} Booking;

typedef struct
{
    char username[MAX_LEN];
    char payment_method[MAX_LEN];
    char transaction_id[MAX_LEN];
    float base_fare;
    float discount;
    float tax;
    float final_fare;
} Payment;

typedef struct
{
    int booking_id;
    char username[MAX_LEN];
    char transaction_id[MAX_LEN];
    int verified;
} Verification;

typedef struct
{
    int trip_id;
    char username[MAX_LEN];
    int rating;
} Rating;

typedef struct
{
    char username[MAX_LEN];
    char type[20];
    char message[201];
} Feedback;

typedef struct
{
    int ticket_id;
    char username[MAX_LEN];
    int trip_id;
    int seat_no;
    float fare;
    char payment_method[MAX_LEN];
    char transaction_id[MAX_LEN];
    char date[30];
} Ticket;

char loggedInUsername[MAX_LEN];
char loggedInRole[MAX_LEN];
int isLoggedIn = 0;

void clearScreen();
void clearInputBuffer();
void getCurrentDate(char *buffer, int size);

void getPasswordMasked(char *buffer, int maxLen);

int generateBookingID3();

void registerUser();
void loginUser();
void logoutUser();
void main_menu();

void showAdminMenu();
void addTrip();
void updateTrip();
void deleteTrip();
void viewAllTrips();
int loadTrips(Trip trips[]);
void saveTrips(Trip trips[], int count);
int findTripIndexByID(Trip trips[], int count, int id);

void manageUsers();
void viewAllUsers();
void deleteUser();

void showAdminDashboard();
int countTotalBookings();
float calculateTotalRevenue();
int findMostBookedTrip();
void showBookingBarChart();

void adminVerifyPayment();
void listPendingVerifications();
int setVerificationByBookingId(int booking_id, int status);
int cancelBookingByAdmin(int booking_id);

void recordPaymentVerification(const char* username, int booking_id, const char* txn, int verified);
int getVerificationByBookingId(int booking_id, Verification* out);

void viewAllFeedback();

void showFileUtilities();
void readFileContent();
void writeTestData();
void clearFileContent();

void showUserMenu();
void viewAvailableTripsForUser();
void bookTrip(const char* username);
void viewBookingHistory(const char* username);
void cancelBooking(const char* username);
float processPayment(const char* username, float baseFare, char* paymentMethod, char* transactionId);
int countUserBookings(const char* username);
void generateTicket(Booking booking, const char* paymentMethod, const char* transactionId);

void manageRatings(const char* username);
void addRating(const char* username);
void showAverageRating();

void submitFeedback(const char* username);
void showHelpCenter();
void selectTheme();

int loadOccupiedSeatsForTrip(int trip_id, int occupied[], int maxn);
void indexToSeatLabel(int idx, char *out);
int seatLabelToIndex(const char *label);
void renderSeatMap(int totalSeats, const int occupied[], int occCount);

int main()
{
#ifdef _WIN32
    system("color 0F");
#endif
    main_menu();
    return 0;
}

void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void clearInputBuffer()
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void getCurrentDate(char *buffer, int size)
{
    time_t t;
    struct tm *tm_info;
    time(&t);
    tm_info = localtime(&t);
    strftime(buffer, size, "%Y-%m-%d", tm_info);
}

void getPasswordMasked(char *buffer, int maxLen)
{
#ifdef _WIN32
    int idx = 0;
    for (;;)
    {
        int ch = _getch();
        if (ch == '\r' || ch == '\n') break;
        if ((ch == 8 || ch == 127))   // backspace
        {
            if (idx > 0)
            {
                idx--;
                printf("\b \b");
            }
            continue;
        }
        if (idx < maxLen - 1 && ch >= 32 && ch <= 126)
        {
            buffer[idx++] = (char)ch;
            putchar('*');
        }
    }
    buffer[idx] = '\0';
    putchar('\n');
#else
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int idx = 0;
    for (;;)
    {
        int ch = getchar();
        if (ch == '\n' || ch == '\r') break;
        if (ch == 127 || ch == 8)
        {
            if (idx > 0)
            {
                idx--;
                printf("\b \b");
                fflush(stdout);
            }
            continue;
        }
        if (idx < maxLen - 1 && ch >= 32 && ch <= 126)
        {
            buffer[idx++] = (char)ch;
            putchar('*');
            fflush(stdout);
        }
    }
    buffer[idx] = '\0';
    putchar('\n');

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif
}

int generateBookingID3()
{
    int used[1000] = {0};
    FILE *file = fopen(BOOKING_FILE, "r");
    if (file)
    {
        Booking b;
        while (fscanf(file, "%d %49s %d %d %f",
                      &b.booking_id, b.username, &b.trip_id, &b.seat_number, &b.final_fare) == 5)
        {
            if (b.booking_id >= 1 && b.booking_id <= 999) used[b.booking_id] = 1;
        }
        fclose(file);
    }
    for (int i = 1; i <= 999; i++)
    {
        if (!used[i]) return i;
    }
    return 1;
}

void main_menu()
{
    int choice;
    while (1)
    {
        printf("\n\n ***** Welcome to RoutePulse ***** \n\n ----- Bus Transport Service ----- \n\n");
        printf("1. Login\n");
        printf("2. Register a User Account\n");
        printf("3. Change Theme\n");
        printf("4. Exit\n");
        printf("\nChoose an option: ");
        if (scanf("%d", &choice) != 1)
        {
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice)
        {
        case 1:
            loginUser();
            if (isLoggedIn)
            {
                if (strcmp(loggedInRole, "admin") == 0)
                {
                    showAdminMenu();
                }
                else
                {
                    showUserMenu();
                }
            }
            break;
        case 2:
            registerUser();
            break;
        case 3:
            selectTheme();
            break;
        case 4:
            printf("\nThank you for using the system. Goodbye!\n");
            exit(0);
        default:
            printf("Invalid choice. Please try again.\n");
        }
        printf("\nPress Enter to continue...");
        getchar();
    }
}

void registerUser()
{
    User newUser;
    FILE *file;
    clearScreen();
    printf("\n--- Register New User Account ---\n");

    printf("Enter username: ");
    fgets(newUser.username, MAX_LEN, stdin);
    newUser.username[strcspn(newUser.username, "\n")] = 0;

    if (strcmp(newUser.username, "admin") == 0)
    {
        printf("\nError: The username 'admin' is reserved.\n");
        return;
    }

    printf("Enter password: ");
    getPasswordMasked(newUser.password, MAX_LEN);

    strcpy(newUser.role, "user");

    file = fopen(USER_FILE, "a");
    if (file == NULL)
    {
        printf("\nError: Could not open user file for writing.\n");
        return;
    }

    /* Store as plain (we only mask on input/output) */
    fprintf(file, "%s %s %s\n", newUser.username, newUser.password, newUser.role);
    fclose(file);
    printf("\nUser account '%s' registered successfully! You can now log in.\n", newUser.username);
}

void loginUser()
{
    char username[MAX_LEN], password[MAX_LEN];
    User storedUser;
    clearScreen();
    printf("\n--- Login ---\n");
    printf("Enter username: ");
    fgets(username, MAX_LEN, stdin);
    username[strcspn(username, "\n")] = 0;

    printf("Enter password: ");
    getPasswordMasked(password, MAX_LEN);

    if (strcmp(username, "admin") == 0 && strcmp(password, "open the door") == 0)
    {
        isLoggedIn = 1;
        strcpy(loggedInUsername, "admin");
        strcpy(loggedInRole, "admin");
        printf("\nAdmin login successful! Welcome, %s.\n", loggedInUsername);
        return;
    }

    FILE *file = fopen(USER_FILE, "r");
    if (file == NULL)
    {
        printf("\nError: No users registered yet or file not found.\n");
        return;
    }

    int found = 0;
    while (fscanf(file, "%49s %49s %49s", storedUser.username, storedUser.password, storedUser.role) == 3)
    {
        if (strcmp(storedUser.username, username) == 0 && strcmp(storedUser.password, password) == 0)
        {
            isLoggedIn = 1;
            strcpy(loggedInUsername, storedUser.username);
            strcpy(loggedInRole, storedUser.role);
            printf("\nLogin successful! Welcome, %s (%s).\n", loggedInUsername, loggedInRole);
            found = 1;
            break;
        }
    }
    fclose(file);

    if (!found)
    {
        printf("\nLogin failed. Invalid username or password.\n");
        isLoggedIn = 0;
    }
}

void logoutUser()
{
    isLoggedIn = 0;
    memset(loggedInUsername, 0, sizeof(loggedInUsername));
    memset(loggedInRole, 0, sizeof(loggedInRole));
    printf("\nYou have been logged out.\n");
}

void showAdminMenu()
{
    int choice;
    while (isLoggedIn)
    {
        clearScreen();
        printf("\n\n--- ADMIN MENU ---\n");
        printf("Welcome, %s!\n", loggedInUsername);
        printf("--------------------\n");
        printf("1. Manage Trips\n");
        printf("2. Manage Users\n");
        printf("3. View Admin Dashboard & Analytics\n");
        printf("4. View All User Feedback\n");
        printf("5. File Utilities (Advanced)\n");
        printf("6. Logout\n");
        printf("\nChoose an option: ");
        if (scanf("%d", &choice) != 1)
        {
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice)
        {
        case 1:
        {
            int sub_choice;
            clearScreen();
            printf("\n--- Trip Management ---\n");
            printf("1. Add New Trip\n");
            printf("2. Update Existing Trip\n");
            printf("3. Delete a Trip\n");
            printf("4. View All Trips\n");
            printf("5. Back to Admin Menu\n");
            printf("Choose an option: ");
            if (scanf("%d", &sub_choice) != 1)
            {
                clearInputBuffer();
                break;
            }
            clearInputBuffer();

            switch (sub_choice)
            {
            case 1:
                addTrip();
                break;
            case 2:
                updateTrip();
                break;
            case 3:
                deleteTrip();
                break;
            case 4:
                viewAllTrips();
                break;
            case 5:
                break;
            default:
                printf("Invalid choice.\n");
            }
            break;
        }
        case 2:
            manageUsers();
            break;
        case 3:
            showAdminDashboard();
            break;
        case 4:
            viewAllFeedback();
            break;
        case 5:
            showFileUtilities();
            break;
        case 6:
            logoutUser();
            return;
        default:
            printf("Invalid choice. Please try again.\n");
        }
        printf("\nPress Enter to continue...");
        getchar();
    }
}

int loadTrips(Trip trips[])
{
    FILE *file = fopen(TRIP_FILE, "r");
    if (!file) return 0;

    int count = 0;
    while (count < MAX_TRIPS && fscanf(file, "%d %49s %49s %49s %49s %d %f",
                                       &trips[count].trip_id, trips[count].origin, trips[count].destination,
                                       trips[count].date, trips[count].time, &trips[count].available_seats, &trips[count].base_fare) == 7)
    {
        count++;
    }
    fclose(file);
    return count;
}

void saveTrips(Trip trips[], int count)
{
    FILE *file = fopen(TRIP_FILE, "w");
    if (!file)
    {
        printf("Error: Could not write to trips.txt\n");
        return;
    }
    for (int i = 0; i < count; i++)
    {
        fprintf(file, "%d %s %s %s %s %d %.2f\n",
                trips[i].trip_id, trips[i].origin, trips[i].destination,
                trips[i].date, trips[i].time, trips[i].available_seats, trips[i].base_fare);
    }
    fclose(file);
}

int findTripIndexByID(Trip trips[], int count, int id)
{
    for (int i = 0; i < count; i++)
    {
        if (trips[i].trip_id == id) return i;
    }
    return -1;
}

void viewAllTrips()
{
    Trip trips[MAX_TRIPS];
    int count = loadTrips(trips);
    clearScreen();
    printf("\n--- All Available Trips ---\n");
    if (count == 0)
    {
        printf("No trips found.\n");
        return;
    }

    printf("%-5s %-12s %-15s %-12s %-10s %-8s %-10s\n", "ID", "Departure", "Destination", "Date", "Time", "Seats", "Fare");
    printf("-----------------------------------------------------------------------------\n");
    for (int i = 0; i < count; i++)
    {
        printf("%-5d %-12s %-15s %-12s %-10s %-8d %-10.2f\n",
               trips[i].trip_id, trips[i].origin, trips[i].destination,
               trips[i].date, trips[i].time, trips[i].available_seats, trips[i].base_fare);
    }
}

void addTrip()
{
    Trip trips[MAX_TRIPS];
    int count = loadTrips(trips);
    if (count >= MAX_TRIPS)
    {
        printf("Cannot add more trips. Database is full.\n");
        return;
    }
    Trip newTrip;

    printf("Enter Trip ID: ");
    if (scanf("%d", &newTrip.trip_id) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    clearInputBuffer();

    if (findTripIndexByID(trips, count, newTrip.trip_id) != -1)
    {
        printf("Trip ID already exists. Use a unique ID.\n");
        return;
    }

    printf("Enter Departure: ");
    fgets(newTrip.origin, MAX_LEN, stdin);
    newTrip.origin[strcspn(newTrip.origin, "\n")] = '\0';

    printf("Enter Destination: ");
    fgets(newTrip.destination, MAX_LEN, stdin);
    newTrip.destination[strcspn(newTrip.destination, "\n")] = '\0';

    printf("Enter Date (YYYY-MM-DD): ");
    fgets(newTrip.date, MAX_LEN, stdin);
    newTrip.date[strcspn(newTrip.date, "\n")] = '\0';

    printf("Enter Time (HH:MM): ");
    fgets(newTrip.time, MAX_LEN, stdin);
    newTrip.time[strcspn(newTrip.time, "\n")] = '\0';

    printf("Enter Available Seats: ");
    if (scanf("%d", &newTrip.available_seats) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }

    printf("Enter Base Fare: ");
    if (scanf("%f", &newTrip.base_fare) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    clearInputBuffer();

    trips[count] = newTrip;
    count++;
    saveTrips(trips, count);
    printf("\nTrip added successfully.\n");
}

void updateTrip()
{
    Trip trips[MAX_TRIPS];
    int count = loadTrips(trips);
    int id;

    printf("Enter Trip ID to update: ");
    if (scanf("%d", &id) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    clearInputBuffer();

    int index = findTripIndexByID(trips, count, id);
    if (index == -1)
    {
        printf("Trip ID not found.\n");
        return;
    }

    printf("Enter new Departure (current: %s): ", trips[index].origin);
    fgets(trips[index].origin, MAX_LEN, stdin);
    trips[index].origin[strcspn(trips[index].origin, "\n")] = '\0';

    printf("Enter new Destination (current: %s): ", trips[index].destination);
    fgets(trips[index].destination, MAX_LEN, stdin);
    trips[index].destination[strcspn(trips[index].destination, "\n")] = '\0';

    printf("Enter new Date (current: %s): ", trips[index].date);
    fgets(trips[index].date, MAX_LEN, stdin);
    trips[index].date[strcspn(trips[index].date, "\n")] = '\0';

    printf("Enter new Time (current: %s): ", trips[index].time);
    fgets(trips[index].time, MAX_LEN, stdin);
    trips[index].time[strcspn(trips[index].time, "\n")] = '\0';

    printf("Enter new Available Seats (current: %d): ", trips[index].available_seats);
    if (scanf("%d", &trips[index].available_seats) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }

    printf("Enter new Base Fare (current: %.2f): ", trips[index].base_fare);
    if (scanf("%f", &trips[index].base_fare) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    clearInputBuffer();

    saveTrips(trips, count);
    printf("\nTrip updated successfully.\n");
}

void deleteTrip()
{
    Trip trips[MAX_TRIPS];
    int count = loadTrips(trips);
    int id;

    printf("Enter Trip ID to delete: ");
    if (scanf("%d", &id) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    clearInputBuffer();

    int index = findTripIndexByID(trips, count, id);
    if (index == -1)
    {
        printf("Trip ID not found.\n");
        return;
    }

    for (int i = index; i < count - 1; i++)
    {
        trips[i] = trips[i + 1];
    }
    count--;
    saveTrips(trips, count);
    printf("\nTrip deleted successfully.\n");
}

void manageUsers()
{
    int choice;
    clearScreen();
    printf("\n--- User Account Management ---\n");
    printf("1. View All Users\n");
    printf("2. Delete a User\n");
    printf("3. Back to Admin Menu\n");
    printf("Choose an option: ");
    if (scanf("%d", &choice) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    switch(choice)
    {
    case 1:
        viewAllUsers();
        break;
    case 2:
        deleteUser();
        break;
    case 3:
        return;
    default:
        printf("Invalid choice.\n");
    }
}

void viewAllUsers()
{
    FILE *file = fopen(USER_FILE, "r");
    if (file == NULL)
    {
        printf("\nError: Cannot open users file.\n");
        return;
    }

    User u;
    clearScreen();
    printf("\n--- All Registered Users ---\n");
    printf("------------------------------\n");
    printf("%-20s | %s\n", "Username", "Role");
    printf("------------------------------\n");

    while (fscanf(file, "%49s %49s %49s", u.username, u.password, u.role) == 3)
    {
        printf("%-20s | %s\n", u.username, u.role);
    }
    printf("------------------------------\n");
    fclose(file);
}

void deleteUser()
{
    char usernameToDelete[MAX_LEN];
    printf("\nEnter username to delete: ");
    fgets(usernameToDelete, MAX_LEN, stdin);
    usernameToDelete[strcspn(usernameToDelete, "\n")] = 0;

    if (strcmp(usernameToDelete, "admin") == 0)
    {
        printf("\nError: Cannot delete the admin account.\n");
        return;
    }

    User users[MAX_USERS];
    int userCount = 0;
    FILE *file = fopen(USER_FILE, "r");
    if (file == NULL)
    {
        printf("Error reading user file.\n");
        return;
    }
    while(userCount < MAX_USERS && fscanf(file, "%49s %49s %49s", users[userCount].username, users[userCount].password, users[userCount].role) == 3)
    {
        userCount++;
    }
    fclose(file);

    int found = 0;
    file = fopen(USER_FILE, "w");
    if (file == NULL)
    {
        printf("Critical Error: Could not write to user file. Aborting.\n");
        return;
    }

    for (int i = 0; i < userCount; i++)
    {
        if (strcmp(users[i].username, usernameToDelete) != 0)
        {
            fprintf(file, "%s %s %s\n", users[i].username, users[i].password, users[i].role);
        }
        else
        {
            found = 1;
        }
    }
    fclose(file);

    if (found)
    {
        printf("\nUser '%s' has been deleted successfully.\n", usernameToDelete);
    }
    else
    {
        printf("\nUser '%s' not found.\n", usernameToDelete);
    }
}

/* ====== Admin Dashboard & Analytics ====== */
void showAdminDashboard()
{
    int choice;
    clearScreen();
    printf("\n--- Admin Dashboard & Analytics ---\n");
    printf("1. Show Total Bookings\n");
    printf("2. Show Total Revenue\n");
    printf("3. Show Most Booked Trip ID\n");
    printf("4. Show Booking Bar Chart\n");
    printf("5. Back to Admin Menu\n");
    printf("6. Verify Payment (Pending List)\n");
    printf("Choose an option: ");
    if (scanf("%d", &choice) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    switch (choice)
    {
    case 1:
        printf("\nTotal Bookings: %d\n", countTotalBookings());
        break;
    case 2:
        printf("\nTotal Revenue: %.2f\n", calculateTotalRevenue());
        break;
    case 3:
    {
        int trip = findMostBookedTrip();
        if (trip != -1)
            printf("\nMost Booked Trip ID: %d\n", trip);
        else
            printf("\nCould not determine most booked trip.\n");
        break;
    }
    case 4:
        showBookingBarChart();
        break;
    case 5:
        return;
    case 6:
        adminVerifyPayment();
        break;
    default:
        printf("Invalid choice.\n");
    }
}

int countTotalBookings()
{
    FILE *file = fopen(BOOKING_FILE, "r");
    if (file == NULL) return 0;
    int count = 0;
    char line[200];
    while (fgets(line, sizeof(line), file))
    {
        count++;
    }
    fclose(file);
    return count;
}

float calculateTotalRevenue()
{
    FILE *file = fopen(BOOKING_FILE, "r");
    if (file == NULL) return 0.0;

    Booking b;
    float total = 0.0;
    while (fscanf(file, "%d %49s %d %d %f", &b.booking_id, b.username, &b.trip_id, &b.seat_number, &b.final_fare) == 5)
    {
        total += b.final_fare;
    }
    fclose(file);
    return total;
}

int findMostBookedTrip()
{
    FILE *file = fopen(BOOKING_FILE, "r");
    if (file == NULL) return -1;

    Booking b;
    int tripCount[MAX_TRIPS * 2] = {0};
    int maxTrip = -1, maxCount = 0;

    while (fscanf(file, "%d %49s %d %d %f", &b.booking_id, b.username, &b.trip_id, &b.seat_number, &b.final_fare) == 5)
    {
        if (b.trip_id >= 0 && b.trip_id < MAX_TRIPS * 2)
        {
            tripCount[b.trip_id]++;
            if (tripCount[b.trip_id] > maxCount)
            {
                maxCount = tripCount[b.trip_id];
                maxTrip = b.trip_id;
            }
        }
    }
    fclose(file);
    return maxTrip;
}

void showBookingBarChart()
{
    FILE *file = fopen(BOOKING_FILE, "r");
    if (file == NULL)
    {
        printf("Error: bookings.txt not found.\n");
        return;
    }

    Booking b;
    int tripCount[MAX_TRIPS * 2] = {0};
    int maxTripId = 0;

    while (fscanf(file, "%d %49s %d %d %f", &b.booking_id, b.username, &b.trip_id, &b.seat_number, &b.final_fare) == 5)
    {
        if (b.trip_id >= 0 && b.trip_id < MAX_TRIPS * 2)
        {
            tripCount[b.trip_id]++;
            if(b.trip_id > maxTripId) maxTripId = b.trip_id;
        }
    }
    fclose(file);

    printf("\n=== Bookings per Trip ID (Bar Chart) ===\n");
    printf("%-10s | %s\n", "Trip ID", "Bookings");
    printf("-----------|---------------------------\n");

    for (int i = 0; i <= maxTripId; i++)
    {
        if (tripCount[i] > 0)
        {
            printf("%-10d | ", i);
            for (int j = 0; j < tripCount[i]; j++)
            {
                printf("*");
            }
            printf(" (%d)\n", tripCount[i]);
        }
    }
    printf("----------------------------------------\n");
}

void adminVerifyPayment()
{
    listPendingVerifications();

    int bookingId;
    printf("\nEnter Booking ID to review (0 to go back): ");
    if (scanf("%d", &bookingId) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();
    if (bookingId == 0) return;

    Verification v;
    if (!getVerificationByBookingId(bookingId, &v))
    {
        printf("No verification record found for Booking ID %03d.\n", bookingId);
        return;
    }
    if (v.verified != 0)
    {
        printf("This booking is already %s.\n", (v.verified==1? "Approved":"Cancelled"));
        return;
    }

    printf("\nSelected: Booking ID %03d | User: %s | Txn: %s\n", v.booking_id, v.username, v.transaction_id);
    printf("Actions:\n");
    printf("1) Approve (mark payment verified)\n");
    printf("2) Cancel Booking (free seat + mark as Cancelled)\n");
    printf("Choose: ");
    int act = 0;
    if (scanf("%d", &act) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    if (act == 1)
    {
        if (setVerificationByBookingId(bookingId, 1))
        {
            printf("Payment Approved.\n");
        }
        else
        {
            printf("Failed to update status.\n");
        }
    }
    else if (act == 2)
    {
        if (cancelBookingByAdmin(bookingId))
        {
            setVerificationByBookingId(bookingId, -1);
            printf("Booking cancelled and seat freed.\n");
        }
        else
        {
            printf("Could not cancel booking (not found?).\n");
        }
    }
    else
    {
        printf("Invalid action.\n");
    }
}

void listPendingVerifications()
{
FILE* f = fopen(VERIFY_FILE, "r");
clearScreen();
printf("\n--- Pending Payment Verifications ---\n");
if (!f)
{
printf("No verification file yet.\n");
return;
}
Verification v;
int any = 0;
printf("----------------------------------------------------------------------------------\n");
printf("%-12s | %-18s | %-16s | %s\n", "Booking ID", "Username", "Transaction ID", "Status");
printf("----------------------------------------------------------------------------------\n");
while (fscanf(f, "%d %49s %49s %d", &v.booking_id, v.username, v.transaction_id, &v.verified) == 4)
{
if (v.verified == 0)
{
printf("%-12d | %-18s | %-16s | Pending\n",
v.booking_id, v.username, v.transaction_id);
any = 1 ;
}
}
fclose(f);
if (!any)
{
printf("No pending items.\n");
}
}

void viewAllFeedback()
{
    FILE *file = fopen(FEEDBACK_FILE, "r");
    if (file == NULL)
    {
        printf("\nNo feedback available yet.\n");
        return;
    }

    Feedback fb;
    clearScreen();
    printf("\n======= All User Feedback =======\n");
    printf("%-20s | %-12s | %s\n", "Username", "Type", "Message");
    printf("------------------------------------------------------------------\n");

    while (fscanf(file, "%49[^|]|%19[^|]|%200[^\n]\n", fb.username, fb.type, fb.message) == 3)
    {
        printf("%-20s | %-12s | %s\n", fb.username, fb.type, fb.message);
    }
    fclose(file);
    printf("=================================\n");
}

void showFileUtilities()
{
    int choice;
    clearScreen();
    printf("\n======= File I/O Utilities (for Debugging) =======\n");
    printf("1. Read and display file content\n");
    printf("2. Write test data to a file\n");
    printf("3. Clear (reset) file content\n");
    printf("4. Back to Admin Menu\n");
    printf("Choose an option: ");
    if (scanf("%d", &choice) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    switch (choice)
    {
    case 1:
        readFileContent();
        break;
    case 2:
        writeTestData();
        break;
    case 3:
        clearFileContent();
        break;
    case 4:
        return;
    default:
        printf("Invalid choice.\n");
    }
}

void readFileContent()
{
    char filename[MAX_LEN], line[256];
    FILE *file;
    printf("\nEnter file name to read (e.g., users.txt): ");
    fgets(filename, sizeof(filename), stdin);
    filename[strcspn(filename, "\n")] = '\0';
    file = fopen(filename, "r");
    if (file == NULL)
    {
        printf("Error: Could not open file '%s'\n", filename);
        return;
    }
    printf("\n--- Contents of %s ---\n", filename);
    while (fgets(line, sizeof(line), file) != NULL)
    {
        printf("%s", line);
    }
    fclose(file);
    printf("\n--- End of File ---\n");
}

void writeTestData()
{
    char filename[MAX_LEN];
    FILE *file;
    printf("\nEnter file name to write test data into: ");
    fgets(filename, sizeof(filename), stdin);
    filename[strcspn(filename, "\n")] = '\0';
    file = fopen(filename, "a");
    if (file == NULL)
    {
        printf("Error opening file '%s'\n", filename);
        return;
    }
    if (strcmp(filename, USER_FILE) == 0)
    {
        fprintf(file, "john password123 user\n");
        fprintf(file, "jane password456 user\n");
    }
    else if (strcmp(filename, TRIP_FILE) == 0)
    {
        fprintf(file, "101 Dhaka Chittagong 2025-12-25 09:00 40 750.00\n");
        fprintf(file, "102 Dhaka Sylhet 2025-12-26 10:30 35 600.00\n");
    }
    else
    {
        fprintf(file, "Test line 1\nTest line 2\n");
    }
    fclose(file);
    printf("Dummy data written to '%s'.\n", filename);
}

void clearFileContent()
{
    char filename[MAX_LEN];
    FILE *file;
    printf("\nEnter file name to clear: ");
    fgets(filename, sizeof(filename), stdin);
    filename[strcspn(filename, "\n")] = '\0';
    file = fopen(filename, "w");
    if (file == NULL)
    {
        printf("Error opening file '%s'\n", filename);
        return;
    }
    fclose(file);
    printf("File '%s' has been cleared.\n", filename);
}

void showUserMenu()
{
    int choice;
    while (isLoggedIn)
    {
        clearScreen();
        printf("\n\n--- USER MENU ---\n");
        printf("Welcome, %s!\n", loggedInUsername);
        printf("-----------------\n");
        printf("1. View Available Trips\n");
        printf("2. Book a Trip\n");
        printf("3. Cancel a Booking\n");
        printf("4. View My Booking History\n");
        printf("5. Rate a Trip / View Ratings\n");
        printf("6. Submit Complaint or Suggestion\n");
        printf("7. Help Center\n");
        printf("8. Logout\n");
        printf("\nChoose an option: ");
        if (scanf("%d", &choice) != 1)
        {
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice)
        {
        case 1:
            viewAllTrips();
            break;
        case 2:
            bookTrip(loggedInUsername);
            break;
        case 3:
            cancelBooking(loggedInUsername);
            break;
        case 4:
            viewBookingHistory(loggedInUsername);
            break;
        case 5:
            manageRatings(loggedInUsername);
            break;
        case 6:
            submitFeedback(loggedInUsername);
            break;
        case 7:
            showHelpCenter();
            break;
        case 8:
            logoutUser();
            return;
        default:
            printf("Invalid choice. Please try again.\n");
        }
        printf("\nPress Enter to continue...");
        getchar();
    }
}

void bookTrip(const char* username)
{
    Trip trips[MAX_TRIPS];
    int tripCount = loadTrips(trips);
    if (tripCount == 0)
    {
        printf("Sorry, there are no trips available to book.\n");
        return;
    }

    viewAllTrips();

    int tripID;
    printf("\nEnter Trip ID to book: ");
    if (scanf("%d", &tripID) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    clearInputBuffer();

    int tripIndex = findTripIndexByID(trips, tripCount, tripID);
    if (tripIndex == -1)
    {
        printf("Trip not found.\n");
        return;
    }

    int occupiedIdx[MAX_BOOKINGS];
    int occCount = loadOccupiedSeatsForTrip(tripID, occupiedIdx, MAX_BOOKINGS);

    int totalSeats = trips[tripIndex].available_seats + occCount;

    if (trips[tripIndex].available_seats <= 0 || totalSeats <= 0)
    {
        printf("Sorry, no available seats on this trip.\n");
        return;
    }

    printf("\nSeats available right now: %d\n", trips[tripIndex].available_seats);

    printf("\n--- Select Your Seat ---\n");
    renderSeatMap(totalSeats, occupiedIdx, occCount);

    char seatLabel[8];
    int chosenSeat = 0;
    while (1)
    {
        printf("\nEnter a seat label (e.g., A1) or 0 to cancel: ");
        fgets(seatLabel, sizeof(seatLabel), stdin);
        seatLabel[strcspn(seatLabel, "\n")] = 0;

        if (strcmp(seatLabel, "0") == 0)
        {
            printf("Booking cancelled.\n");
            return;
        }
        chosenSeat = seatLabelToIndex(seatLabel); // 1-based index
        if (chosenSeat <= 0 || chosenSeat > totalSeats)
        {
            printf("Invalid seat label. Please try again.\n");
            continue;
        }
        int taken = 0;
        for (int i = 0; i < occCount; i++)
        {
            if (occupiedIdx[i] == chosenSeat)
            {
                taken = 1;
                break;
            }
        }
        if (taken)
        {
            printf("Seat %s is already booked. Choose another.\n", seatLabel);
            continue;
        }
        break;
    }

    char paymentMethod[MAX_LEN];
    char transactionId[MAX_LEN];
    float finalFare = processPayment(username, trips[tripIndex].base_fare, paymentMethod, transactionId);

    if (finalFare <= 0)
    {
        printf("\nBooking cancelled due to payment failure.\n");
        return;
    }

    Booking newBooking;
    newBooking.booking_id = generateBookingID3();
    strcpy(newBooking.username, username);
    newBooking.trip_id = tripID;
    newBooking.seat_number = chosenSeat;
    newBooking.final_fare = finalFare;

    trips[tripIndex].available_seats--;
    saveTrips(trips, tripCount);

    FILE *bookingFile = fopen(BOOKING_FILE, "a");
    if (bookingFile == NULL)
    {
        printf("Error: Could not save booking.\n");
        trips[tripIndex].available_seats++;
        saveTrips(trips, tripCount);
        return;
    }
    fprintf(bookingFile, "%d %s %d %d %.2f\n", newBooking.booking_id, newBooking.username, newBooking.trip_id, newBooking.seat_number, newBooking.final_fare);
    fclose(bookingFile);

    recordPaymentVerification(username, newBooking.booking_id, transactionId, 0);

    char chosenLabel[8];
    indexToSeatLabel(chosenSeat, chosenLabel);
    printf("\nBooking successful! Your Booking ID is %03d. Seat: %s\n", newBooking.booking_id, chosenLabel);

    generateTicket(newBooking, paymentMethod, transactionId);
}

void cancelBooking(const char* username)
{
    viewBookingHistory(username);

    FILE* file = fopen(BOOKING_FILE, "r");
    if (file == NULL)
    {
        return;
    }

    Booking b_check;
    int userHasBookings = 0;
    while (fscanf(file, "%d %49s %d %d %f", &b_check.booking_id, b_check.username, &b_check.trip_id, &b_check.seat_number, &b_check.final_fare) == 5)
    {
        if (strcmp(b_check.username, username) == 0)
        {
            userHasBookings = 1;
            break;
        }
    }
    fclose(file);

    if (!userHasBookings)
    {
        return;
    }

    int bookingIdToCancel;
    printf("\nEnter the Booking ID you wish to cancel (or 0 to go back): ");
    if (scanf("%d", &bookingIdToCancel) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    if (bookingIdToCancel == 0)
    {
        return;
    }

    Booking bookings[MAX_BOOKINGS];
    int bookingCount = 0;
    file = fopen(BOOKING_FILE, "r");
    if (file == NULL)
    {
        printf("Error: Could not read booking data.\n");
        return;
    }
    while (bookingCount < MAX_BOOKINGS && fscanf(file, "%d %49s %d %d %f", &bookings[bookingCount].booking_id, bookings[bookingCount].username, &bookings[bookingCount].trip_id, &bookings[bookingCount].seat_number, &bookings[bookingCount].final_fare) == 5)
    {
        bookingCount++;
    }
    fclose(file);

    Trip trips[MAX_TRIPS];
    int tripCount = loadTrips(trips);

    int bookingIndex = -1;
    int tripIdToUpdate = -1;

    for (int i = 0; i < bookingCount; i++)
    {
        if (bookings[i].booking_id == bookingIdToCancel && strcmp(bookings[i].username, username) == 0)
        {
            bookingIndex = i;
            tripIdToUpdate = bookings[i].trip_id;
            break;
        }
    }

    if (bookingIndex == -1)
    {
        printf("\nError: Booking ID %03d not found or you do not have permission to cancel it.\n", bookingIdToCancel);
        return;
    }

    int tripIndex = findTripIndexByID(trips, tripCount, tripIdToUpdate);

    if (tripIndex != -1)
    {
        trips[tripIndex].available_seats++;
    }
    else
    {
        printf("\nWarning: Could not find the associated trip to update seat count, but will still cancel booking record.\n");
    }

    FILE* bookingFile = fopen(BOOKING_FILE, "w");
    if (bookingFile == NULL)
    {
        printf("\nCritical Error: Could not update bookings file. Aborting to prevent data loss.\n");
        return;
    }
    for (int i = 0; i < bookingCount; i++)
    {
        if (i != bookingIndex)
        {
            fprintf(bookingFile, "%d %s %d %d %.2f\n", bookings[i].booking_id, bookings[i].username, bookings[i].trip_id, bookings[i].seat_number, bookings[i].final_fare);
        }
    }
    fclose(bookingFile);

    if (tripIndex != -1)
    {
        saveTrips(trips, tripCount);
    }

    setVerificationByBookingId(bookingIdToCancel, -1);

    printf("\nBooking %03d has been successfully cancelled.\n", bookingIdToCancel);
    printf("The seat has been made available again.\n");
}

float processPayment(const char* username, float baseFare, char* paymentMethod, char* transactionId)
{
    Payment p;
    strcpy(p.username, username);
    p.base_fare = baseFare;

    int bookingCount = countUserBookings(username);
    printf("\nYou have %d previous booking(s).\n", bookingCount);

    if (bookingCount > 2)
    {
        p.discount = p.base_fare * 0.10f;
        printf("Congratulations! You are eligible for a 10%% frequent traveler discount.\n");
    }
    else
    {
        p.discount = 0.0f;
        printf("Book more trips to become eligible for a discount!\n");
    }

    float fare_after_discount = p.base_fare - p.discount;
    p.tax = fare_after_discount * 0.05f;
    p.final_fare = fare_after_discount + p.tax;

    int opt = 0;
    printf("\n--- Payment Methods ---\n");
    printf("1) bKash\n");
    printf("2) Nagad\n");
    printf("3) Rocket\n");
    printf("Pay to (Admin): 01317735730\n");
    do
    {
        printf("Choose an option (1-3): ");
        if (scanf("%d", &opt) != 1)
        {
            clearInputBuffer();
            opt = 0;
        }
        else clearInputBuffer();
        if (opt < 1 || opt > 3) printf("Invalid choice. Try again.\n");
    }
    while (opt < 1 || opt > 3);

    switch (opt)
    {
    case 1:
        strcpy(p.payment_method, "bKash");
        break;
    case 2:
        strcpy(p.payment_method, "Nagad");
        break;
    case 3:
        strcpy(p.payment_method, "Rocket");
        break;
    }
    strcpy(paymentMethod, p.payment_method);

    printf("Enter Transaction ID: ");
    fgets(p.transaction_id, MAX_LEN, stdin);
    p.transaction_id[strcspn(p.transaction_id, "\n")] = 0;
    strcpy(transactionId, p.transaction_id);

    printf("\n--- Payment Summary ---\n");
    printf("Method         : %s\n", p.payment_method);
    printf("Admin Number   : 01317735730\n");
    printf("Transaction ID : %s\n", p.transaction_id);
    printf("Base Fare      : %.2f\n", p.base_fare);
    printf("Discount       : -%.2f\n", p.discount);
    printf("Tax (5%%)        : +%.2f\n", p.tax);
    printf("--------------------------\n");
    printf("Final Fare     : %.2f\n", p.final_fare);
    printf("--------------------------\n");

    FILE *file = fopen(PAYMENT_FILE, "a");
    if (file != NULL)
    {
        fprintf(file, "%s %s %s %.2f %.2f %.2f %.2f\n",
                p.username, p.payment_method, p.transaction_id,
                p.base_fare, p.discount, p.tax, p.final_fare);
        fclose(file);
    }

    return p.final_fare;
}

int countUserBookings(const char* username)
{
    FILE *file = fopen(BOOKING_FILE, "r");
    if (file == NULL) return 0;

    Booking b;
    int count = 0;
    while (fscanf(file, "%d %49s %d %d %f", &b.booking_id, b.username, &b.trip_id, &b.seat_number, &b.final_fare) == 5)
    {
        if (strcmp(b.username, username) == 0)
        {
            count++;
        }
    }
    fclose(file);
    return count;
}

void generateTicket(Booking booking, const char* paymentMethod, const char* transactionId)
{
    Ticket t;
    t.ticket_id = (int)time(NULL) % 100000;
    strcpy(t.username, booking.username);
    t.trip_id = booking.trip_id;
    t.seat_no = booking.seat_number;
    t.fare = booking.final_fare;
    strcpy(t.payment_method, paymentMethod);
    strncpy(t.transaction_id, transactionId, MAX_LEN-1);
    t.transaction_id[MAX_LEN-1] = '\0';
    getCurrentDate(t.date, sizeof(t.date));

    char seatLabel[8];
    indexToSeatLabel(t.seat_no, seatLabel);

    printf("\n========== Your Transport Ticket ==========\n");
    printf(" Ticket ID      : %d\n", t.ticket_id);
    printf(" Username       : %s\n", t.username);
    printf(" Trip ID        : %d\n", t.trip_id);
    printf(" Booking ID     : %03d\n", booking.booking_id);
    printf(" Seat           : %s\n", seatLabel);
    printf(" Fare           : %.2f\n", t.fare);
    printf(" Payment Method : %s\n", t.payment_method);
    printf(" Txn ID         : %s\n", t.transaction_id);
    printf(" Date           : %s\n", t.date);
    printf("===========================================\n");

    FILE *file = fopen(TICKET_FILE, "w");
    if (file != NULL)
    {
        fprintf(file, "========== Transport Ticket ==========\n");
        fprintf(file, "Ticket ID      : %d\n", t.ticket_id);
        fprintf(file, "Username       : %s\n", t.username);
        fprintf(file, "Trip ID        : %d\n", t.trip_id);
        fprintf(file, "Booking ID     : %03d\n", booking.booking_id);
        fprintf(file, "Seat           : %s\n", seatLabel);
        fprintf(file, "Fare           : %.2f\n", t.fare);
        fprintf(file, "Payment Method : %s\n", t.payment_method);
        fprintf(file, "Transaction ID : %s\n", t.transaction_id);
        fprintf(file, "Date           : %s\n", t.date);
        fprintf(file, "======================================\n");
        fclose(file);
        printf("\nTicket has been saved to %s\n", TICKET_FILE);
    }
}

void viewBookingHistory(const char* username)
{
    FILE *file = fopen(BOOKING_FILE, "r");
    if (file == NULL)
    {
        printf("\nNo booking history found.\n");
        return;
    }

    Booking b;
    int found = 0;
    clearScreen();
    printf("\n--- Booking History for %s ---\n", username);
    printf("---------------------------------------------------------------------------------\n");
    printf("%-12s | %-8s | %-8s | %-10s | %s\n", "Booking ID", "Trip ID", "Seat", "Fare", "Payment Status");
    printf("---------------------------------------------------------------------------------\n");

    while (fscanf(file, "%d %49s %d %d %f", &b.booking_id, b.username, &b.trip_id, &b.seat_number, &b.final_fare) == 5)
    {
        if (strcmp(b.username, username) == 0)
        {
            char label[8];
            indexToSeatLabel(b.seat_number, label);

            Verification v;
            int hasVer = getVerificationByBookingId(b.booking_id, &v);
            const char* status = "N/A";
            if (hasVer)
            {
                if (v.verified == 1) status = "Approved";
                else if (v.verified == 0) status = "Pending";
                else if (v.verified == -1) status = "Cancelled";
            }

            printf("%03d         | %-8d | %-8s | %-10.2f | %s\n", b.booking_id, b.trip_id, label, b.final_fare, status);
            found = 1;
        }
    }
    if (!found)
    {
        printf("No bookings found for user: %s\n", username);
    }
    printf("---------------------------------------------------------------------------------\n");
    fclose(file);
}

void manageRatings(const char* username)
{
    int choice;
    clearScreen();
    printf("\n--- Trip Ratings ---\n");
    printf("1. Add a Rating for a Trip\n");
    printf("2. Show Average Rating for a Trip\n");
    printf("3. Back to User Menu\n");
    printf("Choose an option: ");
    if (scanf("%d", &choice) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    switch(choice)
    {
    case 1:
        addRating(username);
        break;
    case 2:
        showAverageRating();
        break;
    case 3:
        return;
    default:
        printf("Invalid choice.\n");
    }
}

void addRating(const char* username)
{
    Rating r;
    strcpy(r.username, username);
    printf("Enter Trip ID to rate: ");
    if (scanf("%d", &r.trip_id) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }

    int hasBooked = 0;
    FILE *bookingFile = fopen(BOOKING_FILE, "r");
    if (bookingFile != NULL)
    {
        Booking b;
        while (fscanf(bookingFile, "%d %49s %d %d %f", &b.booking_id, b.username, &b.trip_id, &b.seat_number, &b.final_fare) == 5)
        {
            if (strcmp(b.username, username) == 0 && b.trip_id == r.trip_id)
            {
                hasBooked = 1;
                break;
            }
        }
        fclose(bookingFile);
    }

    if (!hasBooked)
    {
        printf("You can only rate trips you have booked.\n");
        clearInputBuffer();
        return;
    }

    printf("Enter your rating (1-5): ");
    if (scanf("%d", &r.rating) != 1)
    {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    clearInputBuffer();

    if (r.rating < 1 || r.rating > 5)
    {
        printf("Invalid rating. Please enter a value between 1 and 5.\n");
        return;
    }

    FILE *ratingFile = fopen(RATING_FILE, "a");
    if (ratingFile == NULL)
    {
        printf("Error: Could not save rating.\n");
        return;
    }
    fprintf(ratingFile, "%d %s %d\n", r.trip_id, r.username, r.rating);
    fclose(ratingFile);
    printf("Thank you for your rating!\n");
}

void showAverageRating()
{
    int tripId;
    printf("Enter Trip ID to see its average rating: ");
    if (scanf("%d", &tripId) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    FILE *file = fopen(RATING_FILE, "r");
    if (file == NULL)
    {
        printf("No ratings submitted yet.\n");
        return;
    }

    Rating r;
    int ratingSum = 0;
    int ratingCount = 0;
    while (fscanf(file, "%d %49s %d", &r.trip_id, r.username, &r.rating) == 3)
    {
        if (r.trip_id == tripId)
        {
            ratingSum += r.rating;
            ratingCount++;
        }
    }
    fclose(file);

    if (ratingCount > 0)
    {
        float avg = (float)ratingSum / ratingCount;
        printf("Average rating for Trip %d is: %.2f / 5.0 (from %d ratings)\n", tripId, avg, ratingCount);
    }
    else
    {
        printf("No ratings found for Trip %d.\n");
    }
}

void submitFeedback(const char* username)
{
    Feedback fb;
    strcpy(fb.username, username);
    int choice;

    printf("\n--- Submit Feedback ---\n");
    printf("1. Submit a Complaint\n");
    printf("2. Submit a Suggestion\n");
    printf("Choose type: ");
    if (scanf("%d", &choice) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    if (choice == 1)
    {
        strcpy(fb.type, "Complaint");
    }
    else if (choice == 2)
    {
        strcpy(fb.type, "Suggestion");
    }
    else
    {
        printf("Invalid choice.\n");
        return;
    }

    printf("Enter your message (max 200 characters):\n");
    fgets(fb.message, 200, stdin);
    fb.message[strcspn(fb.message, "\n")] = '\0';

    FILE *file = fopen(FEEDBACK_FILE, "a");
    if (file == NULL)
    {
        printf("Error: Could not submit feedback.\n");
        return;
    }
    fprintf(file, "%s|%s|%s\n", fb.username, fb.type, fb.message);
    fclose(file);
    printf("Thank you for your feedback!\n");
}

void showHelpCenter()
{
    int choice;
    clearScreen();
    printf("----WELCOME TO TRANSPORT BOOKING SYSTEM HELP CENTER----\n");
    while (1)
    {
        printf("\nPlease choose a question (Enter the number):\n");
        printf("1.How to book a ticket?\n");
        printf("2.How to cancel a booking?\n");
        printf("3.How to contact support?\n");
        printf("4.How to check booking history?\n");
        printf("5.What are the payment methods?\n");
        printf("Your choice: ");
        if (scanf("%d", &choice) != 1)
        {
            clearInputBuffer();
            return;
        }
        clearInputBuffer();
        switch (choice)
        {
        case 1:
            printf("\nTo book a ticket, go to the booking menu, select your route, choose a seat, and confirm your payment.\n");
            break;
        case 2:
            printf("\nTo cancel a booking, go to the 'My Bookings' section, select the booking, and choose 'Cancel'.\n");
            break;
        case 3:
            printf("\nYou can contact our support via email at support@transport.com or call 01703629682\n");
            break;
        case 4:
            printf("\nTo check your booking history, log in and go to 'My Bookings' to view all your past trips.\n");
            break;
        case 5:
            printf("\nWe accept bKash, Nagad, and Rocket. Please pay to 01317735730 and provide your Transaction ID during booking.\n");
            break;
        default:
            printf("\nInvalid choice.\n");
        }
        return;
    }
}

void selectTheme()
{
    int choice;
    clearScreen();
    printf("\n--- Change Theme ---\n");
    printf("1. Dark mode \n");
    printf("2. white mode \n");
    printf("Choose a theme: ");
    if (scanf("%d", &choice) != 1)
    {
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    switch (choice)
    {
    case 1:
#ifdef _WIN32
        system("color 0F");
#endif
        printf("Theme changed to Light.\n");
        break;
    case 2:
#ifdef _WIN32
        system("color F0");
#endif
        printf("Theme changed to Dark.\n");
        break;
    default:
        printf("Invalid choice.\n");
    }
}

int loadOccupiedSeatsForTrip(int trip_id, int occupied[], int maxn)
{
    FILE *file = fopen(BOOKING_FILE, "r");
    if (!file) return 0;
    Booking b;
    int cnt = 0;
    while (cnt < maxn && fscanf(file, "%d %49s %d %d %f", &b.booking_id, b.username, &b.trip_id, &b.seat_number, &b.final_fare) == 5)
    {
        if (b.trip_id == trip_id)
        {
            occupied[cnt++] = b.seat_number;
        }
    }
    fclose(file);
    return cnt;
}

void indexToSeatLabel(int idx, char *out)
{
    if (idx <= 0)
    {
        strcpy(out, "??");
        return;
    }
    int perRow = 2;
    int row = (idx - 1) / perRow;
    int col = (idx - 1) % perRow;
    char letter = (char)('A' + row);
    int number = col + 1;
    sprintf(out, "%c%d", letter, number);
}

int seatLabelToIndex(const char *label)
{
    if (label == NULL || strlen(label) < 2) return 0;
    char rowChar = label[0];
    if (rowChar >= 'a' && rowChar <= 'z') rowChar = (char)(rowChar - 'a' + 'A');
    if (rowChar < 'A' || rowChar > 'Z') return 0;

    int num = 0;
    if (sscanf(label + 1, "%d", &num) != 1) return 0;
    if (num < 1 || num > 2) return 0;

    int row = rowChar - 'A';
    int perRow = 2;
    return row * perRow + num;
}

void renderSeatMap(int totalSeats, const int occupied[], int occCount)
{
    const int perRow = 2;
    int rows = (totalSeats + perRow - 1) / perRow;

    printf("\nLegend: [A1]=available   [XX]=booked\n\n");
    for (int r = 0; r < rows; r++)
    {
        for (int c = 1; c <= perRow; c++)
        {
            int idx = r * perRow + c;
            if (idx > totalSeats) break;
            int taken = 0;
            for (int k = 0; k < occCount; k++)
            {
                if (occupied[k] == idx)
                {
                    taken = 1;
                    break;
                }
            }
            char label[8];
            indexToSeatLabel(idx, label);
            if (taken)
            {
                printf("[XX]  ");
            }
            else
            {
                if (strlen(label) == 2)      printf("[%s ] ", label);
                else if (strlen(label) == 3) printf("[%s] ", label);
                else                          printf("[%s] ", label);
            }
        }
        printf("\n");
    }
}

void recordPaymentVerification(const char* username, int booking_id, const char* txn, int verified)
{
    FILE* f = fopen(VERIFY_FILE, "a");
    if (!f)
    {
        printf("Warning: could not open %s to record verification.\n", VERIFY_FILE);
        return;
    }
    fprintf(f, "%d %s %s %d\n", booking_id, username, txn, verified);
    fclose(f);
}

int getVerificationByBookingId(int booking_id, Verification* out)
{
    FILE* f = fopen(VERIFY_FILE, "r");
    if (!f) return 0;
    Verification v;
    int found = 0;
    while (fscanf(f, "%d %49s %49s %d", &v.booking_id, v.username, v.transaction_id, &v.verified) == 4)
    {
        if (v.booking_id == booking_id)
        {
            if (out) *out = v;
            found = 1;
            break;
        }
    }
    fclose(f);
    return found;
}

int setVerificationByBookingId(int booking_id, int status)
{
    Verification list[MAX_BOOKINGS];
    int n = 0;

    FILE* f = fopen(VERIFY_FILE, "r");
    if (f)
    {
        while (n < MAX_BOOKINGS && fscanf(f, "%d %49s %49s %d",
                                          &list[n].booking_id, list[n].username, list[n].transaction_id, &list[n].verified) == 4)
        {
            n++;
        }
        fclose(f);
    }
    else
    {
        return 0;
    }

    int updated = 0;
    for (int i = 0; i < n; i++)
    {
        if (list[i].booking_id == booking_id)
        {
            list[i].verified = status;
            updated = 1;
            break;
        }
    }

    if (updated)
    {
        f = fopen(VERIFY_FILE, "w");
        if (!f)
        {
            printf("Error: Could not open %s for writing.\n", VERIFY_FILE);
            return 0;
        }
        for (int i = 0; i < n; i++)
        {
            fprintf(f, "%d %s %s %d\n", list[i].booking_id, list[i].username, list[i].transaction_id, list[i].verified);
        }
        fclose(f);
    }
    return updated;
}

int cancelBookingByAdmin(int booking_id)
{
    Booking bookings[MAX_BOOKINGS];
    int bookingCount = 0;

    FILE* f = fopen(BOOKING_FILE, "r");
    if (!f) return 0;
    while (bookingCount < MAX_BOOKINGS && fscanf(f, "%d %49s %d %d %f",
            &bookings[bookingCount].booking_id, bookings[bookingCount].username,
            &bookings[bookingCount].trip_id, &bookings[bookingCount].seat_number,
            &bookings[bookingCount].final_fare) == 5)
    {
        bookingCount++;
    }
    fclose(f);

    int idx = -1;
    for (int i = 0; i < bookingCount; i++)
    {
        if (bookings[i].booking_id == booking_id)
        {
            idx = i;
            break;
        }
    }
    if (idx == -1) return 0;

    Trip trips[MAX_TRIPS];
    int tc = loadTrips(trips);
    int tIdx = findTripIndexByID(trips, tc, bookings[idx].trip_id);
    if (tIdx != -1)
    {
        trips[tIdx].available_seats++;
        saveTrips(trips, tc);
    }

    f = fopen(BOOKING_FILE, "w");
    if (!f) return 0;
    for (int i = 0; i < bookingCount; i++)
    {
        if (i != idx)
        {
            fprintf(f, "%d %s %d %d %.2f\n", bookings[i].booking_id, bookings[i].username,
                    bookings[i].trip_id, bookings[i].seat_number, bookings[i].final_fare);
        }
    }
    fclose(f);
    return 1;
}
