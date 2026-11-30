// ./overflow $(python3 -c 'print("A"*10000)')
// cat /proc/$(pgrep sleep)/maps

#include <string.h>
#include <stdio.h>

int main(int argc, char *argv[])
{
    char buffer[50];
    strcpy(buffer, argv[1]);
    printf("Bylo zadáno: %s\n", buffer);
    return 0;
}

