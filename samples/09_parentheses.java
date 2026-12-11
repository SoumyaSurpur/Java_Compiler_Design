// Sample 09: Parentheses Overriding Precedence
// Tests: using parentheses to group sub-expressions
public class Parentheses {
    public static void main(String[] args) {
        int r1 = (10 + 5) * 2;
        int r2 = (50 - 20) / (2 + 3);
        int r3 = ((10 + 2) * (8 - 3)) / 5;
        System.out.println(r1);
        System.out.println(r2);
        System.out.println(r3);
    }
}
