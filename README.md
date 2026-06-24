# brainfrick C

This program is a:
> Brainfrick interpreter in C.

# Features

- Implements the entire* brainfrick.
- Compresses some brainfrick instructions — into one instruction.

# Limitations

- The maximum addressable cell is `4,294,967,295`.
- The total offset of a sequence of consecutive `<` or `>` instructions cannot exceed `2,147,483,648` at any time.
- There cannot be more than `4,294,967,296` consecutive `.` instructions.
- There cannot be more than `4,294,967,296` consecutive `,` instructions.
- A loop body cannot contain more than `4,294,967,296` instructions.
- Loops cannot be nested more than `2,147,483,648` times.

# How to build

Just compile the `brainfrick.c` with your favorite C compiler and you can use the program!


