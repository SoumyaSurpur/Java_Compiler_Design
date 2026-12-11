// Sample 08: Operator Precedence
// Tests: multiplication and division having higher precedence than addition and subtraction
public class OperatorPrecedence {
    public static void main(String[] args) {
        int r1 = 10 + 5 * 2;
        int r2 = 50 - 20 / 4;
        int r3 = 10 + 6 * 4 / 2;
        int r4 = 30 / 5 * 2;
        System.out.println(r1);
        System.out.println(r2);
        System.out.println(r3);
        System.out.println(r4);
    }
}
