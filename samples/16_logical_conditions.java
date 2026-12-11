// Sample 16: Logical and relational conditions
// Demonstrates: &&, ||, !, <, >, <=, >=, ==, != inside if statements
public class LogicalConditions {
    public static void main(String[] args) {
        int age = 21;
        int score = 78;
        if (age >= 18 && score >= 50) {
            System.out.println("ELIGIBLE");
        }
        if (age < 18 || score < 35) {
            System.out.println("NOT ELIGIBLE");
        }
        if (!(score == 0)) {
            System.out.println("SCORE EXISTS");
        }
    }
}
