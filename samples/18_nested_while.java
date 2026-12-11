// Sample 18: Nested while loops
// Demonstrates: one while loop inside another while loop
public class NestedWhile {
    public static void main(String[] args) {
        int row = 1;
        while (row <= 3) {
            int col = 1;
            while (col <= 2) {
                System.out.println(col);
                col++;
            }
            row++;
        }
    }
}
