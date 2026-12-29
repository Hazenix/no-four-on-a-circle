import unittest
from verify import determinant, geometry


class InputChecks(unittest.TestCase):
    def test_empty_invalid_board(self):
        for n in (0, -1, True, 3.5):
            with self.assertRaises(ValueError):
                determinant.verify([], n, 0)
            with self.assertRaises(ValueError):
                geometry.verify(n, 0, [])

    def test_both_implementations(self):
        for verify in (lambda pts: determinant.verify(pts, 9, 4),
                       lambda pts: geometry.verify(9, 4, pts)):
            three = [[0,0], [1,1], [2,2]]
            for tail in [[], [[-1,0]], [[1,9]], [[1,1]], [[1,False]], [[1,1.0]],
                         [["3",0]], [[0]], [[0,2,1]], [[0,2],[0,3]]]:
                with self.assertRaises(ValueError):
                    verify(three+tail)
            self.assertTrue(verify(three+[[1,0]])["valid"])
            self.assertFalse(verify(three+[[6,6]])["valid"])
            # Center (1/2, 3/2) and radius sqrt(5/2).
            self.assertFalse(verify([[0,0],[1,3],[2,1],[2,2]])["valid"])
