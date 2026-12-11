// Sample 11: Division by Zero Handling
// Tests: safe runtime detection of division by zero in Mini JVM
public class DivByZero {
    public static void main(String[] args) {
        int a = 42;
        int b = 0;
        int result = a / b;
        System.out.println(result);
    }
}
