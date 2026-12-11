// Sample 15: Nested if-else statements
// Demonstrates: an if-else inside another if-else
public class NestedIfElse {
    public static void main(String[] args) {
        int marks = 82;
        if (marks >= 40) {
            if (marks >= 75) {
                System.out.println("DISTINCTION");
            } else {
                System.out.println("PASS");
            }
        } else {
            System.out.println("FAIL");
        }
    }
}
