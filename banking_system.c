
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#define FILE_NAME "accounts.dat"
#define TEMP_FILE "accounts_temp.dat"

typedef struct
{
    int accountNumber;
    char name[50];
    double balance;
} Account;

int readInteger(const char *message)
{
    char input[100];
    char *end;
    long value;

    while (1)
    {
        printf("%s", message);

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            return -1;
        }

        errno = 0;
        value = strtol(input, &end, 10);

        if (end == input || errno == ERANGE ||
            value < 0 || value > INT_MAX)
        {
            printf("Invalid input. Enter a valid positive number.\n");
            continue;
        }

        while (*end == ' ' || *end == '\t')
        {
            end++;
        }

        if (*end != '\n' && *end != '\0')
        {
            printf("Invalid input. Enter numbers only.\n");
            continue;
        }

        return (int)value;
    }
}

double readAmount(const char *message)
{
    char input[100];
    char *end;
    double amount;

    while (1)
    {
        printf("%s", message);

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            return -1.0;
        }

        errno = 0;
        amount = strtod(input, &end);

        if (end == input || errno == ERANGE ||
            amount <= 0.0 || amount > 1000000000000.0)
        {
            printf("Invalid amount. Enter a positive amount.\n");
            continue;
        }

        while (*end == ' ' || *end == '\t')
        {
            end++;
        }

        if (*end != '\n' && *end != '\0')
        {
            printf("Invalid amount. Enter numbers only.\n");
            continue;
        }

        return amount;
    }
}

int readName(char name[], size_t size)
{
    printf("Enter account holder name: ");

    if (fgets(name, (int)size, stdin) == NULL)
    {
        return 0;
    }

    if (strchr(name, '\n') == NULL)
    {
        int ch;

        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        printf("Name is too long.\n");
        return 0;
    }

    name[strcspn(name, "\n")] = '\0';

    if (name[0] == '\0')
    {
        printf("Name cannot be empty.\n");
        return 0;
    }

    return 1;
}

int accountExists(int accountNumber)
{
    FILE *file = fopen(FILE_NAME, "rb");
    Account account;

    if (file == NULL)
    {
        return 0;
    }

    while (fread(&account, sizeof(Account), 1, file) == 1)
    {
        if (account.accountNumber == accountNumber)
        {
            fclose(file);
            return 1;
        }
    }

    fclose(file);
    return 0;
}

void createAccount(void)
{
    Account account;
    FILE *file;

    printf("\n--- Create Account ---\n");

    account.accountNumber = readInteger("Enter account number: ");

    if (account.accountNumber <= 0)
    {
        printf("Invalid account number.\n");
        return;
    }

    if (accountExists(account.accountNumber))
    {
        printf("Account number already exists.\n");
        return;
    }

    if (!readName(account.name, sizeof(account.name)))
    {
        return;
    }

    account.balance = readAmount("Enter initial deposit: ");

    if (account.balance <= 0.0)
    {
        printf("Invalid initial deposit.\n");
        return;
    }

    file = fopen(FILE_NAME, "ab");

    if (file == NULL)
    {
        printf("Unable to open account file.\n");
        return;
    }

    if (fwrite(&account, sizeof(Account), 1, file) != 1)
    {
        printf("Error saving account.\n");
        fclose(file);
        return;
    }

    if (fclose(file) != 0)
    {
        printf("Error closing account file.\n");
        return;
    }

    printf("Account created successfully!\n");
}

void updateBalance(int accountNumber, double amount, int isDeposit)
{
    FILE *file = fopen(FILE_NAME, "rb");
    FILE *temp;
    Account account;
    int found = 0;
    int success = 1;

    if (file == NULL)
    {
        printf("No accounts found.\n");
        return;
    }

    temp = fopen(TEMP_FILE, "wb");

    if (temp == NULL)
    {
        printf("Unable to update account file.\n");
        fclose(file);
        return;
    }

    while (fread(&account, sizeof(Account), 1, file) == 1)
    {
        if (account.accountNumber == accountNumber)
        {
            found = 1;

            if (isDeposit)
            {
                account.balance += amount;
            }
            else
            {
                if (account.balance < amount)
                {
                    printf("Insufficient balance.\n");
                    success = 0;
                }
                else
                {
                    account.balance -= amount;
                }
            }
        }

        if (fwrite(&account, sizeof(Account), 1, temp) != 1)
        {
            success = 0;
            break;
        }
    }

    if (ferror(file))
    {
        success = 0;
    }

    if (fclose(file) != 0)
    {
        success = 0;
    }

    if (fclose(temp) != 0)
    {
        success = 0;
    }

    if (!found)
    {
        printf("Account not found.\n");
        remove(TEMP_FILE);
        return;
    }

    if (!success)
    {
        printf("Account update failed. Original data preserved.\n");
        remove(TEMP_FILE);
        return;
    }

    if (rename(TEMP_FILE, "accounts_new.dat") != 0)
    {
        printf("Unable to prepare updated account file.\n");
        remove(TEMP_FILE);
        return;
    }

    if (remove(FILE_NAME) != 0)
    {
        printf("Unable to replace account file.\n");
        remove("accounts_new.dat");
        return;
    }

    if (rename("accounts_new.dat", FILE_NAME) != 0)
    {
        printf("Unable to finalize account update.\n");
        return;
    }

    if (isDeposit)
    {
        printf("Deposit successful!\n");
    }
    else
    {
        printf("Withdrawal successful!\n");
    }
}

void depositMoney(void)
{
    int accountNumber;
    double amount;

    printf("\n--- Deposit Money ---\n");

    accountNumber = readInteger("Enter account number: ");

    if (accountNumber <= 0)
    {
        printf("Invalid account number.\n");
        return;
    }

    amount = readAmount("Enter deposit amount: ");

    if (amount <= 0.0)
    {
        printf("Invalid amount.\n");
        return;
    }

    updateBalance(accountNumber, amount, 1);
}

void withdrawMoney(void)
{
    int accountNumber;
    double amount;

    printf("\n--- Withdraw Money ---\n");

    accountNumber = readInteger("Enter account number: ");

    if (accountNumber <= 0)
    {
        printf("Invalid account number.\n");
        return;
    }

    amount = readAmount("Enter withdrawal amount: ");

    if (amount <= 0.0)
    {
        printf("Invalid amount.\n");
        return;
    }

    updateBalance(accountNumber, amount, 0);
}

void checkBalance(void)
{
    FILE *file;
    Account account;
    int accountNumber;
    int found = 0;

    printf("\n--- Balance Enquiry ---\n");

    accountNumber = readInteger("Enter account number: ");

    if (accountNumber <= 0)
    {
        printf("Invalid account number.\n");
        return;
    }

    file = fopen(FILE_NAME, "rb");

    if (file == NULL)
    {
        printf("No accounts found.\n");
        return;
    }

    while (fread(&account, sizeof(Account), 1, file) == 1)
    {
        if (account.accountNumber == accountNumber)
        {
            printf("\nAccount Number: %d\n", account.accountNumber);
            printf("Account Holder: %s\n", account.name);
            printf("Available Balance: %.2f\n", account.balance);
            found = 1;
            break;
        }
    }

    if (ferror(file))
    {
        printf("Error reading account file.\n");
    }
    else if (!found)
    {
        printf("Account not found.\n");
    }

    fclose(file);
}

int main(void)
{
    int choice;

    while (1)
    {
        printf("\n========== BANKING SYSTEM ==========\n");
        printf("1. Create Account\n");
        printf("2. Deposit Money\n");
        printf("3. Withdraw Money\n");
        printf("4. Balance Enquiry\n");
        printf("5. Exit\n");
        printf("====================================\n");

        choice = readInteger("Enter your choice: ");

        if (choice == -1)
        {
            printf("\nInput ended. Exiting program.\n");
            break;
        }

        switch (choice)
        {
            case 1:
                createAccount();
                break;

            case 2:
                depositMoney();
                break;

            case 3:
                withdrawMoney();
                break;

            case 4:
                checkBalance();
                break;

            case 5:
                printf("Thank you for using our Banking System!\n");
                return 0;

            default:
                printf("Invalid choice. Please select 1 to 5.\n");
        }
    }

    return 0;
}
