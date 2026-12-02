#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX 7

// Game variables
int bridgeHealth = 100;
int score = 0;
int crossed = 0;
int totalPeople = MAX;
int gameOver = 0;

// Scoring and Stratergy variables
int operations = 0;
int bonusPoints = 0;
int penaltyPoints = 0;

int heavyPushed = 0;
int heavyPopped = 0;

// Person structure
struct Person
{
    int id;
    int isHeavy;
    int damage;
};

// Array of people
struct Person people[MAX];

// Queue declaration
struct Person queue[MAX];

int front = -1;
int rear = -1;

// Stack declaration
struct Person stack[MAX];

int top = -1;


// ===================================
// QUEUE OPERATIONS
// ===================================

// Enqueue
void enqueue(struct Person p)
{
    if ((rear + 1) % MAX == front)
    {
        printf("Queue Overflow!\n");
        return;
    }

    if (front == -1)
    {
        front = 0;
        rear = 0;
    }
    else
    {
        rear = (rear + 1) % MAX;
    }

    queue[rear] = p;
}

// Dequeue
struct Person dequeue()
{
    struct Person p = {-1, 0, 0};

    if (front == -1)
    {
        printf("Queue Underflow!\n");
        return p;
    }

    p = queue[front];

    if (front == rear)
    {
        front = -1;
        rear = -1;
    }
    else
    {
        front = (front + 1) % MAX;
    }

    return p;
}

// Queue Peek
struct Person peek()
{
    struct Person p = {-1, 0, 0};

    if (front == -1)
    {
        printf("Queue is empty!\n");
        return p;
    }

    return queue[front];
}

// Display Queue
void displayQueue()
{
    int i;

    printf("\nQUEUE (FIFO)\n");

    if (front == -1)
    {
        printf("[ EMPTY ]\n");
        return;
    }

    printf("FRONT -> ");

    i = front;

    while (1)
    {
        printf("[P%d", queue[i].id);

        if (queue[i].isHeavy == 1)
        {
            printf("-H");
        }

        printf("] ");

        if (i == rear)
        {
            break;
        }

        i = (i + 1) % MAX;
    }

    printf("<- REAR\n");
}


// ===================================
// STACK OPERATIONS
// ===================================

// Push
void push(struct Person p)
{
    if (top == MAX - 1)
    {
        printf("Stack Overflow!\n");
        return;
    }

    top++;

    stack[top] = p;
}

// Pop
struct Person pop()
{
    struct Person p = {-1, 0, 0};

    if (top == -1)
    {
        printf("Stack Underflow!\n");
        return p;
    }

    p = stack[top];

    top--;

    return p;
}

// Stack Peek
struct Person peekStack()
{
    struct Person p = {-1, 0, 0};

    if (top == -1)
    {
        printf("Stack is empty!\n");
        return p;
    }

    return stack[top];
}

// Display Stack
void displayStack()
{
    int i;

    printf("\nSTACK (LIFO)\n");

    if (top == -1)
    {
        printf("[ EMPTY ]\n");
        return;
    }

    for (i = top; i >= 0; i--)
    {
        printf("[ P%d", stack[i].id);

        if (stack[i].isHeavy == 1)
        {
            printf("-H");
        }

        printf(" ]");

        if (i == top)
        {
            printf(" <- TOP");
        }

        printf("\n");
    }
}


// ===================================
// TRANSFER OPERATIONS
// ===================================

// Queue to Stack
void moveToStack()
{
    struct Person p;

    if (front == -1)
    {
        printf("Queue is empty!\n");
        return;
    }

    if (top == MAX - 1)
    {
        printf("Stack is full!\n");
        return;
    }

    p = dequeue();

    push(p);

    // Update operations and score
    operations++;

    score -= 2;
    penaltyPoints += 2;

    // Check whether the person is heavy
    if (p.isHeavy == 1)
    {
        heavyPushed = 1;
    }

    printf("P%d moved to Stack!\n", p.id);
    printf("Operation cost: 2 points\n");
}

// Stack to Queue
void moveToQueue()
{
    struct Person p;

    if (top == -1)
    {
        printf("Stack is empty!\n");
        return;
    }

    if ((rear + 1) % MAX == front)
    {
        printf("Queue is full!\n");
        return;
    }

    p = pop();

    enqueue(p);

    // Update operations and score
    operations++;

    score -= 2;
    penaltyPoints += 2;

    // Record the heavy person's return
    if (p.isHeavy == 1)
    {
        heavyPopped = 1;
    }

    printf("P%d moved to Queue!\n", p.id);
    printf("Operation cost: 2 points\n");
}

// Move front person to rear
void moveToRear()
{
    struct Person p;

    if (front == -1)
    {
        printf("Queue is empty!\n");
        return;
    }

    if (front == rear)
    {
        printf("Only one person in Queue!\n");
        return;
    }

    p = dequeue();

    enqueue(p);

    operations++;

    score -= 3;
    penaltyPoints += 3;

    printf("P%d moved to rear!\n", p.id);
    printf("Operation cost: 3 points\n");
}


void crossBridge()
{
    struct Person p;

    // Check whether the queue is empty
    if (front == -1)
    {
        printf("No people waiting in the Queue!\n");
        return;
    }

    // Check the front person
    p = peek();

    // Check bridge health
    if (bridgeHealth <= p.damage)
    {
        bridgeHealth = 0;
        gameOver = 1;

        printf("\nThe bridge has collapsed!\n");
        printf("Person P%d could not cross!\n", p.id);

        return;
    }

    // Remove the person from Queue
    p = dequeue();

    // Update game variables
    bridgeHealth -= p.damage;

    crossed++;

    operations++;

    printf("\nP%d successfully crossed the bridge!\n",
           p.id);

    // Award crossing points
    if (p.isHeavy == 1)
    {
        score += 20;

        printf("Heavy Person Bonus: +20 points\n");

        // Check strategic Stack usage
        if (heavyPushed == 1 &&
            heavyPopped == 1 &&
            crossed == totalPeople)
        {
            score += 30;
            bonusPoints += 30;

            printf("\nSTRATEGIC STACK BONUS!\n");
            printf("Bonus Points: +30\n");
        }
    }
    else
    {
        score += 10;

        printf("Normal Crossing: +10 points\n");
    }

    printf("Damage caused: %d%%\n", p.damage);

    printf("Remaining bridge health: %d%%\n",
           bridgeHealth);

    printf("Current Score: %d\n", score);
}

// ===================================
// GAME INITIALIZATION
// ===================================

void initializePeople()
{
    int i;

    front = -1;
    rear = -1;
    top = -1;

    bridgeHealth = 100;
    score = 0;
    crossed = 0;
    gameOver = 0;

    //Reset scoring variables
    operations = 0;
    bonusPoints = 0;
    penaltyPoints = 0;

    heavyPushed = 0;
    heavyPopped = 0;

    for (i = 0; i < MAX; i++)
    {
        people[i].id = i + 1;

        int heavyIndex = rand() % MAX;

        people[heavyIndex].isHeavy = 1;
        people[heavyIndex].damage = 50;
    }

    // Person 4 is heavy
    people[3].isHeavy = 1;
    people[3].damage = 50;

    // Add everyone to the queue
    for (i = 0; i < MAX; i++)
    {
        enqueue(people[i]);
    }
}

void displayBridge()
{
    int i;
    int blocks = bridgeHealth / 5;

    printf("\nBRIDGE HEALTH\n");

    printf("[");

    for (i = 0; i < 20; i++)
    {
        if (i < blocks)
        {
            printf("#");
        }
        else
        {
            printf("-");
        }
    }

    printf("] %d%%\n", bridgeHealth);
}

void clearScreen()
{
    system("cls");
}
// ===================================
// DISPLAY GAME STATUS
// ===================================

void displayStatus()
{
    printf("\n====================================\n");
    printf("             CROSS ME\n");
    printf("     Bridge Crossing Challenge\n");
    printf("====================================\n");

    printf("Bridge Health: %d%%\n", bridgeHealth);
    printf("Total People: %d\n", totalPeople);

    printf("People Crossed: %d/%d\n",
           crossed, totalPeople);

    printf("Score: %d\n", score);
    printf("Operations: %d\n", operations);
    printf("Bonus Points: %d\n", bonusPoints);
    printf("Penalty Points: %d\n", penaltyPoints);
}

void checkGameStatus()
{
    if (bridgeHealth <= 0)
    {
        gameOver = 1;
    }
    else if (crossed == totalPeople)
    {
        gameOver = 2;
    }
}

void displayRating()
{
    printf("\nPerformance Rating: ");

    if (gameOver != 2)
    {
        printf("Incomplete\n");
    }
    else if (score >= 100)
    {
        printf("S - Excellent Strategy\n");
    }
    else if (score >= 90)
    {
        printf("A - Very Good Strategy\n");
    }
    else if (score >= 80)
    {
        printf("B - Good Performance\n");
    }
    else if (score >= 60)
    {
        printf("C - Average Performance\n");
    }
    else
    {
        printf("D - Needs Improvement\n");
    }
}

void displayResult()
{
    printf("\n====================================\n");

    if (gameOver == 2)
    {
        printf("              YOU WIN!\n");
        printf("Everyone crossed the bridge safely!\n");
    }
    else if (gameOver == 1)
    {
        printf("             GAME OVER!\n");
        printf("The bridge has collapsed!\n");
    }

    printf("====================================\n");

    printf("People Crossed: %d/%d\n",
           crossed, totalPeople);

    printf("Remaining Bridge Health: %d%%\n",
           bridgeHealth);

    printf("\n--------- SCORE REPORT ---------\n");

    printf("Total Operations: %d\n", operations);
    printf("Bonus Points: %d\n", bonusPoints);
    printf("Penalty Points: %d\n", penaltyPoints);
    printf("Final Score: %d\n", score);
    printf("Maximum Score: 106\n");

    displayRating();

    printf("====================================\n");
}

int readChoice()
{
    char input[100];
    char extra;
    int choice;

    printf("\nEnter your choice: ");

    if (fgets(input, sizeof(input), stdin) == NULL)
    {
        return -1;
    }

    if (sscanf(input, "%d %c", &choice, &extra) != 1)
    {
        return -2;
    }

    return choice;
}

void pauseScreen()
{
    int ch;

    printf("\nPress ENTER to continue...");

    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }
}

void displayHome()
{
    printf("============================================\n");
    printf("                                            \n");
    printf("                 CROSS ME                   \n");
    printf("         BRIDGE CROSSING CHALLENGE           \n");
    printf("                                            \n");
    printf("          A DATA STRUCTURES GAME             \n");
    printf("                                            \n");
    printf("============================================\n");

    printf("\n");
    printf("     1. Start Game\n");
    printf("     2. How to Play\n");
    printf("     3. About the Game\n");
    printf("     4. Exit Game\n");
    printf("\n");

    printf("============================================\n");
}

void displayInstructions()
{
    printf("========== HOW TO PLAY ==========\n");

    printf("\nOBJECTIVE:\n");
    printf("Help all seven people cross the bridge.\n");

    printf("\nRULES:\n");
    printf("1. Bridge starts with 100%% health.\n");
    printf("2. Normal person causes 5%% damage.\n");
    printf("3. Heavy person causes 50%% damage.\n");
    printf("4. Queue follows FIFO principle.\n");
    printf("5. Stack follows LIFO principle.\n");
    printf("6. Everyone must cross safely to win.\n");

    printf("\nSCORING:\n");
    printf("Normal crossing : +10 points\n");
    printf("Heavy crossing  : +20 points\n");
    printf("Strategic bonus : +30 points\n");
    printf("Push operation  : -2 points\n");
    printf("Pop operation   : -2 points\n");
    printf("Move to rear    : -3 points\n");

    printf("\nSTRATEGY:\n");
    printf("Move the heavy person into the Stack.\n");
    printf("Let the normal people cross first.\n");
    printf("Return the heavy person to the Queue.\n");
    printf("Cross the heavy person last.\n");

    printf("\nMaximum possible score: 106\n");

    printf("\n=================================\n");
}

void displayAbout()
{
    printf("========== ABOUT THE GAME ==========\n");

    printf("\nGame: Cross Me\n");
    printf("Type: Bridge Crossing Challenge\n");
    printf("Language: C Programming\n");

    printf("\nData Structures Used:\n");
    printf("- Circular Queue\n");
    printf("- Stack\n");
    printf("- Array\n");
    printf("- Structure\n");

    printf("\nDeveloped as a DSA Activity Project.\n");

    printf("\nVersion: 1.0\n");

    printf("\n====================================\n");
}


void displayScene()
{
    int i;
    int index;

    printf("\n========== BRIDGE CROSSING ==========\n\n");

    printf("LEFT BANK                       RIGHT BANK\n\n");

    printf("Waiting: ");

    if (front == -1)
    {
        printf("None");
    }
    else
    {
        index = front;

        while (1)
        {
            printf("P%d", queue[index].id);

            if (queue[index].isHeavy)
            {
                printf("-H");
            }

            printf(" ");

            if (index == rear)
            {
                break;
            }

            index = (index + 1) % MAX;
        }
    }

    printf("\n\n");

    printf("        |                    |\n");
    printf("        |\\                  /|\n");
    printf("________|====================|________\n");
    printf("        |                    |\n");
    printf("        |                    |\n");
    printf("~~~~~~~~~~~~~~~ RIVER ~~~~~~~~~~~~~~~~\n");
    printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");

    printf("\nPeople on right bank: ");

    for (i = 0; i < crossed; i++)
    {
        printf("[O] ");
    }

    if (crossed == 0)
    {
        printf("None");
    }

    printf("\n");
}


void playGame()
{
    int choice;

    initializePeople();

    while (1)
    {
        clearScreen();

        displayStatus();
        displayBridge();
        displayScene();
        displayQueue();
        displayStack();

        // Display final result
        if (gameOver != 0)
        {
            displayResult();

            printf("\n1. Play Again\n");
            printf("2. Return to Home Screen\n");

            choice = readChoice();

            if (choice == -1 || choice == 2)
            {
                return;
            }
            else if (choice == 1)
            {
                initializePeople();
                continue;
            }
            else
            {
                printf("Invalid choice!\n");
                pauseScreen();
                continue;
            }
        }

        // Gameplay menu
        printf("\n========== GAME MENU ==========\n");

        printf("1. Cross Bridge\n");
        printf("2. Push Person to Stack\n");
        printf("3. Pop Person to Queue\n");
        printf("4. Move Person to Rear\n");
        printf("5. Restart Game\n");
        printf("6. Return to Home Screen\n");

        choice = readChoice();

        if (choice == -1)
        {
            return;
        }

        switch (choice)
        {
            case 1:
                crossBridge();
                break;

            case 2:
                moveToStack();
                break;

            case 3:
                moveToQueue();
                break;

            case 4:
                moveToRear();
                break;

            case 5:
                initializePeople();
                printf("Game restarted!\n");
                break;

            case 6:
                return;

            default:
                printf("Invalid choice!\n");
        }

        checkGameStatus();

        pauseScreen();
    }
}

// ===================================
// MAIN FUNCTION
// ===================================


int main()
{
    int choice;

    // Initialize random number generator
    srand((unsigned int)time(NULL));

    while (1)
    {
        clearScreen();

        displayHome();

        choice = readChoice();

        if (choice == -1)
        {
            return 0;
        }

        switch (choice)
        {
            case 1:
                playGame();
                break;

            case 2:
                clearScreen();
                displayInstructions();
                pauseScreen();
                break;

            case 3:
                clearScreen();
                displayAbout();
                pauseScreen();
                break;

            case 4:
                printf("\nThank you for playing Cross Me!\n");
                return 0;

            default:
                printf("Invalid choice!\n");
                pauseScreen();
        }
    }
    return 0;
}