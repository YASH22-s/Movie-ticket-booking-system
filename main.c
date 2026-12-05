
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

#define MAX_MOVIES 50

typedef struct {
    int id;
    char customer[50];
    char movie[40];
    char show[30];
    char dateTime[30];
    int tickets;
    char seats[100];
    int total;
} Booking;

typedef struct {
    char name[40];
    char category[20];
    int price;
} Movie;

Movie movies[MAX_MOVIES];
int movieCount = 0;

char shows[4][30] = {
    "Morning 9:00 AM",
    "Afternoon 12:30 PM",
    "Evening 4:00 PM",
    "Night 8:00 PM"
};


void trim(char *str) {
    int start = 0;

    while (isspace((unsigned char)str[start])) {
        start++;
    }

    if (start > 0) {
        memmove(str, str + start, strlen(str + start) + 1);
    }

    int len = (int)strlen(str);

    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[--len] = '\0';
    }
}


void getCurrentDateTime(char *buffer, int size) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);

    if (local != NULL) {
        strftime(buffer, size, "%d-%m-%Y %I:%M %p", local);
    } else {
        strcpy(buffer, "Date unavailable");
    }
}


int parseBooking(char *line, Booking *b) {
    char copy[400];
    char *parts[8];
    int count = 0;

    strcpy(copy, line);

    char *token = strtok(copy, "|");

    while (token != NULL && count < 8) {
        trim(token);
        parts[count++] = token;
        token = strtok(NULL, "|");
    }

    if (count != 6 && count != 7 && count != 8) {
        return 0;
    }

    b->id = atoi(parts[0]);

    if (b->id <= 0) {
        return 0;
    }

    strcpy(b->customer, parts[1]);
    strcpy(b->movie, parts[2]);
    b->total = 0;

    if (count == 8) {
        strcpy(b->show, parts[3]);
        strcpy(b->dateTime, parts[4]);
        b->tickets = atoi(parts[5]);
        strcpy(b->seats, parts[6]);
        sscanf(parts[7], "Rs. %d", &b->total);
    }
    else if (count == 7) {
        strcpy(b->show, parts[3]);
        strcpy(b->dateTime, "Old Booking");
        b->tickets = atoi(parts[4]);
        strcpy(b->seats, parts[5]);
        sscanf(parts[6], "Rs. %d", &b->total);
    }
    else {
        strcpy(b->show, "Old Booking");
        strcpy(b->dateTime, "Old Booking");
        b->tickets = atoi(parts[3]);
        strcpy(b->seats, parts[4]);
        sscanf(parts[5], "Rs. %d", &b->total);
    }

    return 1;
}

/* Default movies */
void defaultMovies(void) {
    Movie defaults[] = {
        {"3 Idiots", "Bollywood", 180},
        {"Jawan", "Bollywood", 220},
        {"Pushpa", "Bollywood", 200},
        {"Animal", "Bollywood", 250},
        {"Dangal", "Bollywood", 180},
        {"Pathaan", "Bollywood", 220},
        {"Avengers", "Hollywood", 300},
        {"Interstellar", "Hollywood", 250},
        {"Inception", "Hollywood", 220},
        {"Titanic", "Hollywood", 200}
    };

    movieCount = 10;

    for (int i = 0; i < movieCount; i++) {
        movies[i] = defaults[i];
    }
}


void saveMovies(void) {
    FILE *fp = fopen("movies.txt", "w");

    if (fp == NULL) {
        printf("Unable to save movies.txt!\n");
        return;
    }

    for (int i = 0; i < movieCount; i++) {
        fprintf(fp, "%s|%s|%d\n",
                movies[i].name,
                movies[i].category,
                movies[i].price);
    }

    fclose(fp);
}


void loadMovies(void) {
    FILE *fp = fopen("movies.txt", "r");
    char line[150];

    if (fp == NULL) {
        defaultMovies();
        saveMovies();
        return;
    }

    movieCount = 0;

    while (fgets(line, sizeof(line), fp) != NULL &&
           movieCount < MAX_MOVIES) {

        Movie m;

        if (sscanf(line, " %39[^|]|%19[^|]|%d",
                   m.name, m.category, &m.price) == 3) {

            trim(m.name);
            trim(m.category);

            if (m.name[0] != '\0' && m.price > 0) {
                movies[movieCount++] = m;
            }
        }
    }

    fclose(fp);

    if (movieCount == 0) {
        defaultMovies();
        saveMovies();
    }
}

int getNextID(void) {
    FILE *fp = fopen("bookings.txt", "r");
    char line[400];
    Booking b;
    int maxID = 1000;

    if (fp == NULL) {
        return 1001;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (parseBooking(line, &b) && b.id > maxID) {
            maxID = b.id;
        }
    }

    fclose(fp);
    return maxID + 1;
}

/* Validate seat */
int validSeat(char seat[]) {
    if (seat[0] < 'A' || seat[0] > 'F' || seat[1] == '\0') {
        return 0;
    }

    for (int i = 1; seat[i] != '\0'; i++) {
        if (!isdigit((unsigned char)seat[i])) {
            return 0;
        }
    }

    int number = atoi(seat + 1);

    return number >= 1 && number <= 10;
}

/* SEAT ALREADY CHECK KARNE KE LIYE  */
int seatTaken(char movie[], char show[], char seat[]) {
    FILE *fp = fopen("bookings.txt", "r");
    char line[400];
    Booking b;

    if (fp == NULL) {
        return 0;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (parseBooking(line, &b) &&
            strcmp(b.movie, movie) == 0 &&
            strcmp(b.show, show) == 0) {

            char seatCopy[100];
            strcpy(seatCopy, b.seats);

            char *token = strtok(seatCopy, " ,\t\r\n");

            while (token != NULL) {
                if (strcmp(token, seat) == 0) {
                    fclose(fp);
                    return 1;
                }

                token = strtok(NULL, " ,\t\r\n");
            }
        }
    }

    fclose(fp);
    return 0;
}

/* Check duplicate seats in current booking */
int duplicateSeat(char seats[][4], int count, char seat[]) {
    for (int i = 0; i < count; i++) {
        if (strcmp(seats[i], seat) == 0) {
            return 1;
        }
    }

    return 0;
}


void displayMovies(void) {
    printf("\n========== MOVIE COLLECTION ==========\n");

    for (int i = 0; i < movieCount; i++) {
        printf("%2d. %-18s %-10s Rs. %d\n",
               i + 1,
               movies[i].name,
               movies[i].category,
               movies[i].price);
    }
}


void printTicket(int id, char customer[], char movie[],
                 char category[], char show[], char dateTime[],
                 int tickets, char seats[][4], int total) {

    printf("\n");
    printf("========================================\n");
    printf("          MOVIE TICKET RECEIPT          \n");
    printf("========================================\n");
    printf("Booking ID  : %d\n", id);
    printf("Customer    : %s\n", customer);
    printf("Movie       : %s\n", movie);
    printf("Category    : %s\n", category);
    printf("Show        : %s\n", show);
    printf("Date & Time : %s\n", dateTime);
    printf("Tickets     : %d\n", tickets);

    printf("Seats       : ");

    for (int i = 0; i < tickets; i++) {
        printf("%s ", seats[i]);
    }

    printf("\n----------------------------------------\n");
    printf("TOTAL AMOUNT: Rs. %d\n", total);
    printf("========================================\n");
    printf("       THANK YOU! ENJOY YOUR MOVIE      \n");
    printf("========================================\n");
}

/* Book movie ticket */
void bookTicket(void) {
    int movieChoice, showChoice, tickets;
    char customer[50];
    char seats[10][4];
    char inputSeat[4];
    char bookingDateTime[30];
    int total;

    displayMovies();

    printf("\nSelect movie: ");

    if (scanf("%d", &movieChoice) != 1 ||
        movieChoice < 1 || movieChoice > movieCount) {
        printf("Invalid movie selection!\n");
        return;
    }

    Movie selected = movies[movieChoice - 1];

    printf("\n========== SHOW TIMINGS ==========\n");

    for (int i = 0; i < 4; i++) {
        printf("%d. %s\n", i + 1, shows[i]);
    }

    printf("\nSelect show: ");

    if (scanf("%d", &showChoice) != 1 ||
        showChoice < 1 || showChoice > 4) {
        printf("Invalid show selection!\n");
        return;
    }

    char selectedShow[30];
    strcpy(selectedShow, shows[showChoice - 1]);

    printf("\nEnter customer name: ");
    scanf(" %49[^\n]", customer);

    printf("Enter tickets (1-10): ");

    if (scanf("%d", &tickets) != 1 ||
        tickets < 1 || tickets > 10) {
        printf("Invalid ticket quantity!\n");
        return;
    }

    printf("\nAvailable seats: A1 to F10\n");

    for (int i = 0; i < tickets; i++) {
        while (1) {
            printf("Enter seat %d: ", i + 1);

            if (scanf("%3s", inputSeat) != 1) {
                printf("Invalid input!\n");
                return;
            }

            for (int j = 0; inputSeat[j] != '\0'; j++) {
                inputSeat[j] =
                    (char)toupper((unsigned char)inputSeat[j]);
            }

            if (!validSeat(inputSeat)) {
                printf("Invalid seat! Choose A1 to F10.\n");
                continue;
            }

            if (duplicateSeat(seats, i, inputSeat)) {
                printf("Seat already selected!\n");
                continue;
            }

            if (seatTaken(selected.name, selectedShow, inputSeat)) {
                printf("Seat already booked for this show!\n");
                continue;
            }

            strcpy(seats[i], inputSeat);
            break;
        }
    }

    total = tickets * selected.price;

    getCurrentDateTime(bookingDateTime, sizeof(bookingDateTime));

    int id = getNextID();

    FILE *fp = fopen("bookings.txt", "a");

    if (fp == NULL) {
        printf("Unable to open bookings.txt!\n");
        return;
    }

    fprintf(fp, "%d | %s | %s | %s | %s | %d | ",
            id, customer, selected.name,
            selectedShow, bookingDateTime, tickets);

    for (int i = 0; i < tickets; i++) {
        fprintf(fp, "%s ", seats[i]);
    }

    fprintf(fp, "| Rs. %d\n", total);

    fclose(fp);

    printTicket(id, customer, selected.name,
                selected.category, selectedShow,
                bookingDateTime, tickets, seats, total);
}

/* View all bookings */
void viewBookings(void) {
    FILE *fp = fopen("bookings.txt", "r");
    char line[400];

    if (fp == NULL) {
        printf("\nNo bookings found!\n");
        return;
    }

    printf("\n========== BOOKING HISTORY ==========\n");

    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        printf("%s", line);
        found = 1;
    }

    if (!found) {
        printf("No bookings available.\n");
    }

    fclose(fp);
}

/* Search booking */
void searchBooking(void) {
    int id, found = 0;
    char line[400];
    Booking b;

    printf("\nEnter Booking ID: ");

    if (scanf("%d", &id) != 1) {
        printf("Invalid ID!\n");
        return;
    }

    FILE *fp = fopen("bookings.txt", "r");

    if (fp == NULL) {
        printf("No records found!\n");
        return;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (parseBooking(line, &b) && b.id == id) {
            printf("\n========== BOOKING FOUND ==========\n");
            printf("Booking ID  : %d\n", b.id);
            printf("Customer    : %s\n", b.customer);
            printf("Movie       : %s\n", b.movie);
            printf("Show        : %s\n", b.show);
            printf("Date & Time : %s\n", b.dateTime);
            printf("Tickets     : %d\n", b.tickets);
            printf("Seats       : %s\n", b.seats);
            printf("Total       : Rs. %d\n", b.total);
            found = 1;
            break;
        }
    }

    if (!found) {
        printf("\nBooking not found!\n");
    }

    fclose(fp);
}


void cancelBooking(void) {
    int id, found = 0;
    char line[400];
    Booking b;

    printf("\nEnter Booking ID to cancel: ");

    if (scanf("%d", &id) != 1) {
        printf("Invalid ID!\n");
        return;
    }

    FILE *fp = fopen("bookings.txt", "r");

    if (fp == NULL) {
        printf("No bookings available!\n");
        return;
    }

    FILE *temp = fopen("temp.txt", "w");

    if (temp == NULL) {
        fclose(fp);
        printf("Unable to create temporary file!\n");
        return;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (parseBooking(line, &b) && b.id == id) {
            found = 1;
        } else {
            fputs(line, temp);
        }
    }

    fclose(fp);
    fclose(temp);

    if (found) {
        if (remove("bookings.txt") != 0) {
            printf("Unable to update booking file!\n");
            return;
        }

        if (rename("temp.txt", "bookings.txt") != 0) {
            printf("Unable to restore booking file!\n");
            return;
        }

        printf("\nBooking cancelled successfully!\n");
        printf("Seats are now available again.\n");
    } else {
        remove("temp.txt");
        printf("\nBooking ID not found!\n");
    }
}

/* Admin dashboard summary */
void adminSummary(void) {
    FILE *fp = fopen("bookings.txt", "r");
    char line[400];
    Booking b;

    int count = 0;
    int tickets = 0;
    int revenue = 0;

    if (fp != NULL) {
        while (fgets(line, sizeof(line), fp)) {
            if (parseBooking(line, &b)) {
                count++;
                tickets += b.tickets;
                revenue += b.total;
            }
        }

        fclose(fp);
    }

    printf("\n========== ADMIN DASHBOARD ==========\n");
    printf("Total Active Bookings : %d\n", count);
    printf("Total Tickets Sold    : %d\n", tickets);
    printf("Booking Revenue       : Rs. %d\n", revenue);
    printf("Movies Available      : %d\n", movieCount);
    printf("=====================================\n");
}

/* Admin: customer records */
void adminCustomers(void) {
    printf("\n========== CUSTOMER RECORDS ==========\n");
    viewBookings();
}


void addMovie(void) {
    if (movieCount >= MAX_MOVIES) {
        printf("\nMovie limit reached!\n");
        return;
    }

    Movie m;

    printf("\nEnter movie name: ");
    scanf(" %39[^\n]", m.name);

    printf("Enter category (Bollywood/Hollywood): ");
    scanf(" %19s", m.category);

    printf("Enter ticket price: ");

    if (scanf("%d", &m.price) != 1 || m.price <= 0) {
        printf("Invalid price!\n");
        return;
    }

    if (strchr(m.name, '|') != NULL ||
        strchr(m.category, '|') != NULL) {
        printf("The | character is not allowed!\n");
        return;
    }

    for (int i = 0; i < movieCount; i++) {
        if (strcmp(movies[i].name, m.name) == 0) {
            printf("Movie already exists!\n");
            return;
        }
    }

    movies[movieCount++] = m;
    saveMovies();

    printf("\nMovie added successfully!\n");
}


void updatePrice(void) {
    int choice, newPrice;

    printf("\n========== MOVIE PRICE MANAGEMENT ==========\n");

    for (int i = 0; i < movieCount; i++) {
        printf("%d. %s - Rs. %d\n",
               i + 1, movies[i].name, movies[i].price);
    }

    printf("\nSelect movie number: ");

    if (scanf("%d", &choice) != 1 ||
        choice < 1 || choice > movieCount) {
        printf("Invalid selection!\n");
        return;
    }

    printf("Enter new ticket price: ");

    if (scanf("%d", &newPrice) != 1 || newPrice <= 0) {
        printf("Invalid price!\n");
        return;
    }

    movies[choice - 1].price = newPrice;
    saveMovies();

    printf("\nTicket price updated successfully!\n");
}


void adminLogin(void) {
    char username[30];
    char password[30];

    printf("\n========== ADMIN LOGIN ==========\n");

    printf("Username: ");
    scanf("%29s", username);

    printf("Password: ");
    scanf("%29s", password);

    if (strcmp(username, "admin") != 0 ||
        strcmp(password, "admin123") != 0) {
        printf("\nAccess denied! Incorrect login.\n");
        return;
    }

    printf("\nAdmin login successful!\n");

    int choice;

    do {
        printf("\n========== ADMIN PANEL ==========\n");
        printf("1. Dashboard Summary\n");
        printf("2. View Customer Records\n");
        printf("3. Add New Movie\n");
        printf("4. Update Movie Ticket Price\n");
        printf("5. Logout\n");
        printf("================================\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input!\n");
            return;
        }

        switch (choice) {
            case 1:
                adminSummary();
                break;

            case 2:
                adminCustomers();
                break;

            case 3:
                addMovie();
                break;

            case 4:
                updatePrice();
                break;

            case 5:
                printf("\nAdmin logged out successfully!\n");
                break;

            default:
                printf("\nInvalid choice!\n");
        }

    } while (choice != 5);
}


int main(void) {
    int choice;

    loadMovies();

    do {
        printf("\n====================================\n");
        printf("     MOVIE TICKET BOOKING SYSTEM\n");
        printf("====================================\n");
        printf("1. Book Movie Ticket\n");
        printf("2. View All Bookings\n");
        printf("3. Search Booking by ID\n");
        printf("4. Cancel Booking\n");
        printf("5. Admin Login\n");
        printf("6. Exit\n");
        printf("====================================\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input! Restart program.\n");
            return 1;
        }

        switch (choice) {
            case 1:
                bookTicket();
                break;

            case 2:
                viewBookings();
                break;

            case 3:
                searchBooking();
                break;

            case 4:
                cancelBooking();
                break;

            case 5:
                adminLogin();
                break;

            case 6:
                printf("\nThank you for using our system!\n");
                break;

            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (choice != 6);

    return 0;
}
